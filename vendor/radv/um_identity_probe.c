#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <vulkan/vulkan.h>
#include "radv_um.h"

#ifndef SPACE_START
#define SPACE_START 0x400000ull
#endif
#define STRIDE (2ull << 30)
#define CHUNK_BYTES 0xf0000000ull
#define SPACE_END (SPACE_START + 3ull * STRIDE)
#define NCHUNK 3
#define PAGE64K 65536ull
#define CANARY_OFF 0x200000ull
#define CANARY_ADDR (SPACE_START + CANARY_OFF)

static void die(const char *what, VkResult r)
{
   fprintf(stderr, "FAIL %s VkResult=%d\n", what, (int)r);
   exit(1);
}

#define CK(call) do { VkResult r_ = (call); if (r_ != VK_SUCCESS) die(#call, r_); } while (0)

static VkDevice dev;
static VkQueue queue;
static VkCommandBuffer cmd;
static VkFence fence;
static VkBuffer staging_buf;
static VkDeviceMemory staging_mem;

static void copy_to_staging(VkBuffer src)
{
   VkCommandBufferBeginInfo begin = {0};
   begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
   CK(vkBeginCommandBuffer(cmd, &begin));
   VkBufferCopy region = {0, 0, PAGE64K};
   vkCmdCopyBuffer(cmd, src, staging_buf, 1, &region);
   VkBufferMemoryBarrier barrier = {0};
   barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
   barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
   barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
   barrier.buffer = staging_buf;
   barrier.size = VK_WHOLE_SIZE;
   vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 1, &barrier, 0, NULL);
   CK(vkEndCommandBuffer(cmd));
   VkSubmitInfo submit = {0};
   submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
   submit.commandBufferCount = 1;
   submit.pCommandBuffers = &cmd;
   CK(vkQueueSubmit(queue, 1, &submit, fence));
   CK(vkWaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull));
   CK(vkResetFences(dev, 1, &fence));
   CK(vkResetCommandBuffer(cmd, 0));
}

struct canary {
   VkDeviceMemory pool;
   uint64_t addr;
   uint64_t gpu;
   uint64_t bad;
   int placed;
};

static void canary_place(struct canary *c, uint32_t host_type, PFN_vkMapMemory2KHR map2, uint64_t addr)
{
   c->pool = VK_NULL_HANDLE;
   c->addr = addr;
   c->gpu = 0;
   c->bad = PAGE64K / 8;
   c->placed = 0;
   void *reserve = mmap((void *)(uintptr_t)addr, PAGE64K, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if (reserve != (void *)(uintptr_t)addr) {
      if (reserve != MAP_FAILED)
         munmap(reserve, PAGE64K);
      return;
   }
   VkExportMemoryAllocateInfo export_info = {0};
   export_info.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
   export_info.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
   VkMemoryAllocateInfo pool_info = {0};
   pool_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
   pool_info.pNext = &export_info;
   pool_info.allocationSize = PAGE64K;
   pool_info.memoryTypeIndex = host_type;
   if (vkAllocateMemory(dev, &pool_info, NULL, &c->pool) != VK_SUCCESS)
      return;
   void *window = NULL;
   if (vkMapMemory(dev, c->pool, 0, PAGE64K, 0, &window) != VK_SUCCESS)
      return;
   uint64_t *words = window;
   for (uint64_t i = 0; i < PAGE64K / 8; i++)
      words[i] = 0xC0FFEE0000000000ull + i;
   VkMemoryAliasInfoRADV alias = {0};
   alias.sType = VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV;
   alias.pAddress = (void *)(uintptr_t)addr;
   alias.protection = PROT_READ | PROT_WRITE;
   VkMemoryMapInfoKHR show_info = {0};
   show_info.sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
   show_info.pNext = &alias;
   show_info.memory = c->pool;
   show_info.offset = 0;
   show_info.size = PAGE64K;
   void *shown_at = NULL;
   if (map2(dev, &show_info, &shown_at) != VK_SUCCESS || shown_at != (void *)(uintptr_t)addr)
      return;
   if (*(volatile uint64_t *)(uintptr_t)addr != 0xC0FFEE0000000000ull)
      return;
   vkUnmapMemory(dev, c->pool);
   c->placed = 1;
}

static int canary_check(struct canary *c, VkDeviceMemory chunk_mem, VkBuffer *out)
{
   VkBufferCreateInfo ci = {0};
   ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
   ci.size = PAGE64K;
   ci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
   if (vkCreateBuffer(dev, &ci, NULL, out) != VK_SUCCESS)
      return 0;
   if (vkBindBufferMemory(dev, *out, chunk_mem, CANARY_OFF) != VK_SUCCESS)
      return 0;
   VkBufferDeviceAddressInfo dai = {0};
   dai.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
   dai.buffer = *out;
   c->gpu = vkGetBufferDeviceAddress(dev, &dai);
   copy_to_staging(*out);
   void *readback = NULL;
   if (vkMapMemory(dev, staging_mem, 0, PAGE64K, 0, &readback) != VK_SUCCESS)
      return 0;
   c->bad = 0;
   const uint64_t *words = readback;
   for (uint64_t i = 0; i < PAGE64K / 8; i++)
      if (words[i] != 0xC0FFEE0000000000ull + i)
         c->bad++;
   vkUnmapMemory(dev, staging_mem);
   return c->placed && c->gpu == c->addr && c->bad == 0;
}

int main(void)
{
   VkApplicationInfo app = {0};
   app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
   app.apiVersion = VK_API_VERSION_1_3;
   VkInstanceCreateInfo ici = {0};
   ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
   ici.pApplicationInfo = &app;
   VkInstance inst = VK_NULL_HANDLE;
   CK(vkCreateInstance(&ici, NULL, &inst));

   uint32_t ndev = 0;
   CK(vkEnumeratePhysicalDevices(inst, &ndev, NULL));
   VkPhysicalDevice devs[8];
   if (ndev > 8) ndev = 8;
   CK(vkEnumeratePhysicalDevices(inst, &ndev, devs));
   VkPhysicalDevice phys = VK_NULL_HANDLE;
   for (uint32_t i = 0; i < ndev; i++) {
      VkPhysicalDeviceProperties p;
      vkGetPhysicalDeviceProperties(devs[i], &p);
      if (p.vendorID == 0x1002 && p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
         phys = devs[i];
         break;
      }
   }
   if (!phys) die("no AMD discrete GPU", VK_SUCCESS);

   uint32_t nq = 0;
   vkGetPhysicalDeviceQueueFamilyProperties(phys, &nq, NULL);
   VkQueueFamilyProperties qprops[16];
   if (nq > 16) nq = 16;
   vkGetPhysicalDeviceQueueFamilyProperties(phys, &nq, qprops);
   uint32_t qfam = UINT32_MAX;
   for (uint32_t i = 0; i < nq; i++)
      if (qprops[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { qfam = i; break; }
   if (qfam == UINT32_MAX) die("no graphics queue", VK_SUCCESS);

   VkPhysicalDeviceMemoryProperties mp;
   vkGetPhysicalDeviceMemoryProperties(phys, &mp);
   uint32_t host_type = UINT32_MAX;
   for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
      if ((mp.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) ==
          (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) { host_type = i; break; }
   if (host_type == UINT32_MAX) die("no host coherent type", VK_SUCCESS);

   float prio = 1.0f;
   VkDeviceQueueCreateInfo qci = {0};
   qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
   qci.queueFamilyIndex = qfam;
   qci.queueCount = 1;
   qci.pQueuePriorities = &prio;
   const char *exts[] = { VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME, VK_KHR_MAP_MEMORY_2_EXTENSION_NAME,
                          VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME };
   VkPhysicalDeviceBufferDeviceAddressFeatures bda = {0};
   bda.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
   bda.bufferDeviceAddress = VK_TRUE;
   VkDeviceCreateInfo dci = {0};
   dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
   dci.pNext = &bda;
   dci.queueCreateInfoCount = 1;
   dci.pQueueCreateInfos = &qci;
   dci.enabledExtensionCount = 3;
   dci.ppEnabledExtensionNames = exts;
   CK(vkCreateDevice(phys, &dci, NULL, &dev));
   vkGetDeviceQueue(dev, qfam, 0, &queue);

   PFN_vkMapMemory2KHR map2 = (PFN_vkMapMemory2KHR)vkGetDeviceProcAddr(dev, "vkMapMemory2KHR");
   if (!map2) die("vkMapMemory2KHR missing", VK_SUCCESS);
   PFN_vkGetMemoryHostPointerPropertiesEXT get_hp =
      (PFN_vkGetMemoryHostPointerPropertiesEXT)vkGetDeviceProcAddr(dev, "vkGetMemoryHostPointerPropertiesEXT");
   if (!get_hp) die("vkGetMemoryHostPointerPropertiesEXT missing", VK_SUCCESS);

   VkMemoryAllocateInfo anchor_info = {0};
   anchor_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
   anchor_info.allocationSize = PAGE64K;
   anchor_info.memoryTypeIndex = host_type;
   VkDeviceMemory anchor = VK_NULL_HANDLE;
   CK(vkAllocateMemory(dev, &anchor_info, NULL, &anchor));

   VkMemoryAliasInfoRADV alias = {0};
   alias.sType = VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV;
   alias.pAddress = (void *)(uintptr_t)SPACE_START;
   alias.protection = VK_MEMORY_ALIAS_SPACE_BIT_RADV;
   VkMemoryMapInfoKHR declare_info = {0};
   declare_info.sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
   declare_info.pNext = &alias;
   declare_info.memory = anchor;
   declare_info.offset = 0;
   declare_info.size = SPACE_END - SPACE_START;
   void *out = NULL;
   CK(map2(dev, &declare_info, &out));
   printf("space declared start=0x%llx end=0x%llx\n", (unsigned long long)SPACE_START, (unsigned long long)SPACE_END);

   struct canary canaries[2] = {{0}};
   canary_place(&canaries[0], host_type, map2, SPACE_START + CANARY_OFF);
   canary_place(&canaries[1], host_type, map2, SPACE_START + 2ull * STRIDE + CANARY_OFF);
   printf("canary place: lo=0x%llx placed=%d hi=0x%llx placed=%d\n",
          (unsigned long long)canaries[0].addr, canaries[0].placed,
          (unsigned long long)canaries[1].addr, canaries[1].placed);

   VkMemoryHostPointerPropertiesEXT hp = {0};
   hp.sType = VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT;
   CK(get_hp(dev, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, (void *)(uintptr_t)SPACE_START, &hp));
   uint32_t import_type = UINT32_MAX;
   for (uint32_t i = 0; i < 32; i++)
      if (hp.memoryTypeBits & (1u << i)) { import_type = i; break; }
   if (import_type == UINT32_MAX) die("no import memory type", VK_SUCCESS);

   VkCommandPoolCreateInfo pci = {0};
   pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
   pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
   pci.queueFamilyIndex = qfam;
   VkCommandPool pool = VK_NULL_HANDLE;
   CK(vkCreateCommandPool(dev, &pci, NULL, &pool));
   VkCommandBufferAllocateInfo cai = {0};
   cai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
   cai.commandPool = pool;
   cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
   cai.commandBufferCount = 1;
   CK(vkAllocateCommandBuffers(dev, &cai, &cmd));
   VkFenceCreateInfo fci = {0};
   fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
   CK(vkCreateFence(dev, &fci, NULL, &fence));

   VkMemoryAllocateInfo staging_info = {0};
   staging_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
   staging_info.allocationSize = PAGE64K;
   staging_info.memoryTypeIndex = host_type;
   CK(vkAllocateMemory(dev, &staging_info, NULL, &staging_mem));
   VkBufferCreateInfo staging_ci = {0};
   staging_ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
   staging_ci.size = PAGE64K;
   staging_ci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
   CK(vkCreateBuffer(dev, &staging_ci, NULL, &staging_buf));
   CK(vkBindBufferMemory(dev, staging_buf, staging_mem, 0));

   VkDeviceMemory mems[NCHUNK] = {0};
   VkBuffer bufs[NCHUNK] = {0};
   int all_identity = 1, all_zero = 1, canary_lo = 0, canary_hi = 0;
   for (unsigned c = 0; c < NCHUNK; c++) {
      uint64_t base = SPACE_START + (uint64_t)c * STRIDE;
      uint64_t size = SPACE_END - base < CHUNK_BYTES ? SPACE_END - base : CHUNK_BYTES;
      VkImportMemoryHostPointerInfoEXT imp = {0};
      imp.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT;
      imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
      imp.pHostPointer = (void *)(uintptr_t)base;
      VkMemoryAllocateInfo ai = {0};
      ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
      ai.pNext = &imp;
      ai.allocationSize = size;
      ai.memoryTypeIndex = import_type;
      CK(vkAllocateMemory(dev, &ai, NULL, &mems[c]));

      VkBufferCreateInfo bci = {0};
      bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
      bci.size = PAGE64K;
      bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
      CK(vkCreateBuffer(dev, &bci, NULL, &bufs[c]));
      CK(vkBindBufferMemory(dev, bufs[c], mems[c], 0));
      VkBufferDeviceAddressInfo bdai = {0};
      bdai.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
      bdai.buffer = bufs[c];
      uint64_t gpu = vkGetBufferDeviceAddress(dev, &bdai);
      int identity = gpu == base;
      if (!identity) all_identity = 0;

      copy_to_staging(bufs[c]);
      void *readback = NULL;
      CK(vkMapMemory(dev, staging_mem, 0, PAGE64K, 0, &readback));
      uint64_t nonzero = 0;
      const uint64_t *rwords = readback;
      for (uint64_t i = 0; i < PAGE64K / 8; i++)
         if (rwords[i]) nonzero++;
      vkUnmapMemory(dev, staging_mem);
      if (nonzero) all_zero = 0;
      printf("chunk=%u base=0x%llx size=0x%llx gpu=0x%llx identity=%d readback_nonzero=%llu\n", c,
             (unsigned long long)base, (unsigned long long)size, (unsigned long long)gpu, identity,
             (unsigned long long)nonzero);
      fflush(stdout);

      if ((c == 0 || c == 2) && canaries[c == 0 ? 0 : 1].pool) {
         struct canary *ca = &canaries[c == 0 ? 0 : 1];
         VkBuffer canary_buf = VK_NULL_HANDLE;
         int ok = canary_check(ca, mems[c], &canary_buf);
         if (ca->gpu != ca->addr)
            all_identity = 0;
         if (c == 0)
            canary_lo = ok;
         else
            canary_hi = ok;
         printf("canary[%s] gpu=0x%llx cpu=0x%llx identity=%d data_match=%d bad=%llu\n",
                c == 0 ? "lo" : "hi", (unsigned long long)ca->gpu, (unsigned long long)ca->addr,
                ca->gpu == ca->addr, ca->bad == 0, (unsigned long long)ca->bad);
         vkDestroyBuffer(dev, canary_buf, NULL);
         fflush(stdout);
      }
   }

   CK(vkDeviceWaitIdle(dev));
   for (unsigned c = 0; c < NCHUNK; c++) {
      vkDestroyBuffer(dev, bufs[c], NULL);
      vkFreeMemory(dev, mems[c], NULL);
   }
   vkDestroyBuffer(dev, staging_buf, NULL);
   vkFreeMemory(dev, staging_mem, NULL);
   vkDestroyFence(dev, fence, NULL);
   vkDestroyCommandPool(dev, pool, NULL);
   for (unsigned i = 0; i < 2; i++)
      if (canaries[i].pool)
         vkFreeMemory(dev, canaries[i].pool, NULL);
   vkFreeMemory(dev, anchor, NULL);
   vkDestroyDevice(dev, NULL);
   vkDestroyInstance(inst, NULL);
   printf("all_identity=%d all_zero=%d canary_lo=%d canary_hi=%d\n", all_identity, all_zero, canary_lo, canary_hi);
   return all_identity && all_zero && canary_lo && canary_hi ? 0 : 2;
}

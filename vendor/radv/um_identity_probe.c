#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <vulkan/vulkan.h>
#include "radv_um.h"

#define SPACE_START 0x400000ull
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

   int canary = 0;
   VkDeviceMemory pool_mem = VK_NULL_HANDLE;
   void *reserve = mmap((void *)(uintptr_t)CANARY_ADDR, PAGE64K, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   if (reserve == (void *)(uintptr_t)CANARY_ADDR) {
      VkExportMemoryAllocateInfo pool_export = {0};
      pool_export.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
      pool_export.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
      VkMemoryAllocateInfo pool_info = {0};
      pool_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
      pool_info.pNext = &pool_export;
      pool_info.allocationSize = PAGE64K;
      pool_info.memoryTypeIndex = host_type;
      CK(vkAllocateMemory(dev, &pool_info, NULL, &pool_mem));
      void *window = NULL;
      CK(vkMapMemory(dev, pool_mem, 0, PAGE64K, 0, &window));
      uint64_t *words = window;
      for (uint64_t i = 0; i < PAGE64K / 8; i++)
         words[i] = 0xC0FFEE0000000000ull + i;
      VkMemoryAliasInfoRADV show_alias = {0};
      show_alias.sType = VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV;
      show_alias.pAddress = (void *)(uintptr_t)CANARY_ADDR;
      show_alias.protection = PROT_READ | PROT_WRITE;
      VkMemoryMapInfoKHR show_info = {0};
      show_info.sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
      show_info.pNext = &show_alias;
      show_info.memory = pool_mem;
      show_info.offset = 0;
      show_info.size = PAGE64K;
      void *shown_at = NULL;
      VkResult shown = map2(dev, &show_info, &shown_at);
      canary = shown == VK_SUCCESS && shown_at == (void *)(uintptr_t)CANARY_ADDR &&
               *(volatile uint64_t *)(uintptr_t)CANARY_ADDR == 0xC0FFEE0000000000ull;
      printf("canary alias cpu=%d at=0x%llx result=%d\n", canary, (unsigned long long)CANARY_ADDR, (int)shown);
      vkUnmapMemory(dev, pool_mem);
   } else {
      if (reserve != MAP_FAILED)
         munmap(reserve, PAGE64K);
      printf("canary alias cpu=skip (address busy)\n");
   }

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
   VkBuffer canary_buf = VK_NULL_HANDLE;
   int all_identity = 1, all_zero = 1, canary_gpu = 0;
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

      if (c == 0 && canary) {
         VkBufferCreateInfo cci = {0};
         cci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
         cci.size = PAGE64K;
         cci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
         CK(vkCreateBuffer(dev, &cci, NULL, &canary_buf));
         CK(vkBindBufferMemory(dev, canary_buf, mems[0], CANARY_OFF));
         VkBufferDeviceAddressInfo cdai = {0};
         cdai.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
         cdai.buffer = canary_buf;
         uint64_t cgpu = vkGetBufferDeviceAddress(dev, &cdai);
         copy_to_staging(canary_buf);
         CK(vkMapMemory(dev, staging_mem, 0, PAGE64K, 0, &readback));
         uint64_t bad = 0;
         const uint64_t *cwords = readback;
         for (uint64_t i = 0; i < PAGE64K / 8; i++)
            if (cwords[i] != 0xC0FFEE0000000000ull + i) bad++;
         vkUnmapMemory(dev, staging_mem);
         canary_gpu = bad == 0;
         printf("canary gpu=0x%llx cpu=0x%llx identity=%d data_match=%d bad=%llu\n",
                (unsigned long long)cgpu, (unsigned long long)CANARY_ADDR, cgpu == CANARY_ADDR, canary_gpu,
                (unsigned long long)bad);
         if (cgpu != CANARY_ADDR) all_identity = 0;
         fflush(stdout);
      }
   }

   CK(vkDeviceWaitIdle(dev));
   if (canary_buf) vkDestroyBuffer(dev, canary_buf, NULL);
   for (unsigned c = 0; c < NCHUNK; c++) {
      vkDestroyBuffer(dev, bufs[c], NULL);
      vkFreeMemory(dev, mems[c], NULL);
   }
   vkDestroyBuffer(dev, staging_buf, NULL);
   vkFreeMemory(dev, staging_mem, NULL);
   vkDestroyFence(dev, fence, NULL);
   vkDestroyCommandPool(dev, pool, NULL);
   if (pool_mem) vkFreeMemory(dev, pool_mem, NULL);
   vkFreeMemory(dev, anchor, NULL);
   vkDestroyDevice(dev, NULL);
   vkDestroyInstance(inst, NULL);
   printf("all_identity=%d all_zero=%d canary_cpu=%d canary_gpu=%d\n", all_identity, all_zero, canary, canary_gpu);
   return all_identity && all_zero && canary_gpu ? 0 : 2;
}

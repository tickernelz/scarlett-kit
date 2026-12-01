#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <vulkan/vulkan.h>
#include <libdrm/drm_fourcc.h>

struct record
{
    uint32_t magic;
    uint32_t width;
    uint32_t height;
    uint32_t bytes;
    uint32_t dxgi;
    uint32_t layout;
    uint32_t row_pitch_bytes;
    uint32_t reserved;
    uint64_t size_bytes;
};

static VkInstance instance;
static VkPhysicalDevice physical;
static VkDevice device;
static VkQueue queue;
static uint32_t queue_family;
static VkCommandPool pool;
static VkPhysicalDeviceMemoryProperties memory_properties;

#define CHECK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { fprintf(stderr, "%s failed: %d\n", #x, (int)r_); return -1; } } while (0)

static uint64_t modifier_for(uint32_t layout)
{
    if (layout == 0x100)
        return DRM_FORMAT_MOD_LINEAR;
    uint64_t tile = layout == 0x109 ? AMD_FMT_MOD_TILE_GFX9_64K_S : AMD_FMT_MOD_TILE_GFX9_64K_D;
    return AMD_FMT_MOD | AMD_FMT_MOD_SET(TILE_VERSION, AMD_FMT_MOD_TILE_VER_GFX9) | AMD_FMT_MOD_SET(TILE, tile);
}

static int modifier_supported(VkFormat format, uint64_t modifier)
{
    VkDrmFormatModifierPropertiesListEXT list = {VK_STRUCTURE_TYPE_DRM_FORMAT_MODIFIER_PROPERTIES_LIST_EXT};
    VkFormatProperties2 props = {VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &list};
    vkGetPhysicalDeviceFormatProperties2(physical, format, &props);
    VkDrmFormatModifierPropertiesEXT* mods = calloc(list.drmFormatModifierCount, sizeof(*mods));
    list.pDrmFormatModifierProperties = mods;
    vkGetPhysicalDeviceFormatProperties2(physical, format, &props);
    int found = 0;
    for (uint32_t i = 0; i < list.drmFormatModifierCount; ++i)
        if (mods[i].drmFormatModifier == modifier && mods[i].drmFormatModifierPlaneCount == 1 &&
            (mods[i].drmFormatModifierTilingFeatures & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT))
            found = 1;
    free(mods);
    return found;
}

static int memory_type(uint32_t bits, VkMemoryPropertyFlags want)
{
    for (uint32_t i = 0; i < memory_properties.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (memory_properties.memoryTypes[i].propertyFlags & want) == want)
            return (int)i;
    return -1;
}

static int host_buffer(VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer* buffer, VkDeviceMemory* memory, void** map)
{
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = usage;
    CHECK(vkCreateBuffer(device, &bi, NULL, buffer));
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(device, *buffer, &req);
    int type = memory_type(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (type < 0)
        return -1;
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = (uint32_t)type;
    CHECK(vkAllocateMemory(device, &ai, NULL, memory));
    CHECK(vkBindBufferMemory(device, *buffer, *memory, 0));
    CHECK(vkMapMemory(device, *memory, 0, VK_WHOLE_SIZE, 0, map));
    return 0;
}

static int64_t readback(const struct record* rec, uint64_t modifier, const uint8_t* tiled, const uint8_t* linear, uint64_t* vk_size)
{
    VkFormat format = rec->bytes == 1 ? VK_FORMAT_R8_UNORM : VK_FORMAT_R8G8B8A8_UNORM;
    if (!modifier_supported(format, modifier))
        return -2;
    VkSubresourceLayout plane = {0};
    plane.rowPitch = rec->row_pitch_bytes;
    VkImageDrmFormatModifierExplicitCreateInfoEXT explicit_info = {VK_STRUCTURE_TYPE_IMAGE_DRM_FORMAT_MODIFIER_EXPLICIT_CREATE_INFO_EXT};
    explicit_info.drmFormatModifier = modifier;
    explicit_info.drmFormatModifierPlaneCount = 1;
    explicit_info.pPlaneLayouts = &plane;
    VkImageCreateInfo ii = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &explicit_info};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = format;
    ii.extent.width = rec->width;
    ii.extent.height = rec->height;
    ii.extent.depth = 1;
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT;
    ii.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    ii.initialLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
    VkImage image;
    if (vkCreateImage(device, &ii, NULL, &image) != VK_SUCCESS)
        return -3;
    VkMemoryRequirements ireq;
    vkGetImageMemoryRequirements(device, image, &ireq);
    vk_size[0] = ireq.size;

    VkBufferCreateInfo ai_info = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    ai_info.size = rec->size_bytes;
    ai_info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer alias;
    CHECK(vkCreateBuffer(device, &ai_info, NULL, &alias));
    VkMemoryRequirements breq;
    vkGetBufferMemoryRequirements(device, alias, &breq);
    int type = memory_type(ireq.memoryTypeBits & breq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type < 0)
        return -4;
    VkMemoryAllocateInfo mi = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    mi.allocationSize = ireq.size > breq.size ? ireq.size : breq.size;
    mi.memoryTypeIndex = (uint32_t)type;
    VkDeviceMemory memory;
    CHECK(vkAllocateMemory(device, &mi, NULL, &memory));
    CHECK(vkBindImageMemory(device, image, memory, 0));
    CHECK(vkBindBufferMemory(device, alias, memory, 0));

    uint64_t linear_size = (uint64_t)rec->width * rec->height * rec->bytes;
    VkBuffer upload, down;
    VkDeviceMemory upload_memory, down_memory;
    void* upload_map;
    void* down_map;
    if (host_buffer(rec->size_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &upload, &upload_memory, &upload_map) ||
        host_buffer(linear_size, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &down, &down_memory, &down_map))
        return -5;
    memcpy(upload_map, tiled, rec->size_bytes);
    memset(down_map, 0xcd, linear_size);

    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VkCommandBuffer cmd;
    CHECK(vkAllocateCommandBuffers(device, &cai, &cmd));
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    CHECK(vkBeginCommandBuffer(cmd, &bi));
    VkBufferCopy copy = {0, 0, rec->size_bytes};
    vkCmdCopyBuffer(cmd, upload, alias, 1, &copy);
    VkMemoryBarrier mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    VkImageMemoryBarrier ib = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    ib.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    ib.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    ib.oldLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
    ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    ib.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    ib.image = image;
    ib.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ib.subresourceRange.levelCount = 1;
    ib.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 1, &ib);
    VkBufferImageCopy region = {0};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width = rec->width;
    region.imageExtent.height = rec->height;
    region.imageExtent.depth = 1;
    vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down, 1, &region);
    VkMemoryBarrier hb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &hb, 0, NULL, 0, NULL);
    CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    CHECK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE));
    CHECK(vkQueueWaitIdle(queue));

    int64_t mismatched = 0;
    const uint8_t* got = down_map;
    for (uint64_t e = 0; e < (uint64_t)rec->width * rec->height; ++e)
        if (memcmp(got + e * rec->bytes, linear + e * rec->bytes, rec->bytes) != 0)
            ++mismatched;

    vkFreeCommandBuffers(device, pool, 1, &cmd);
    vkDestroyBuffer(device, upload, NULL);
    vkDestroyBuffer(device, down, NULL);
    vkFreeMemory(device, upload_memory, NULL);
    vkFreeMemory(device, down_memory, NULL);
    vkDestroyBuffer(device, alias, NULL);
    vkDestroyImage(device, image, NULL);
    vkFreeMemory(device, memory, NULL);
    return mismatched;
}

static int setup(void)
{
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    CHECK(vkCreateInstance(&ici, NULL, &instance));
    uint32_t n = 1;
    VkResult er = vkEnumeratePhysicalDevices(instance, &n, &physical);
    if ((er != VK_SUCCESS && er != VK_INCOMPLETE) || n == 0)
        return -1;
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical, &props);
    printf("device %s driver 0x%x\n", props.deviceName, props.driverVersion);
    vkGetPhysicalDeviceMemoryProperties(physical, &memory_properties);
    uint32_t qn = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &qn, NULL);
    VkQueueFamilyProperties qp[16];
    if (qn > 16)
        qn = 16;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &qn, qp);
    for (queue_family = 0; queue_family < qn; ++queue_family)
        if (qp[queue_family].queueFlags & VK_QUEUE_GRAPHICS_BIT)
            break;
    float priority = 1.0f;
    VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = queue_family;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    const char* ext = VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME;
    VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = &ext;
    CHECK(vkCreateDevice(physical, &dci, NULL, &device));
    vkGetDeviceQueue(device, queue_family, 0, &queue);
    VkCommandPoolCreateInfo pci = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.queueFamilyIndex = queue_family;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    CHECK(vkCreateCommandPool(device, &pci, NULL, &pool));
    return 0;
}

static int compare_names(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: %s <directory of xg_*.bin records from xg_addrlib_diff.exe>\n", argv[0]);
        return 2;
    }
    if (setup())
        return 2;
    DIR* dir = opendir(argv[1]);
    if (!dir)
        return 2;
    char* names[512];
    int count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) && count < 512)
        if (strncmp(entry->d_name, "xg_", 3) == 0)
            names[count++] = strdup(entry->d_name);
    closedir(dir);
    qsort(names, (size_t)count, sizeof(names[0]), compare_names);

    unsigned tested = 0, equal = 0, unsupported = 0, failed = 0, controls = 0, controls_caught = 0;
    uint64_t elements = 0, mismatched_total = 0;
    for (int i = 0; i < count; ++i)
    {
        char path[4096];
        snprintf(path, sizeof(path), "%s/%s", argv[1], names[i]);
        FILE* f = fopen(path, "rb");
        struct record rec;
        if (!f || fread(&rec, sizeof(rec), 1, f) != 1 || rec.magic != 0x31475858u)
            return 2;
        uint64_t linear_size = (uint64_t)rec.width * rec.height * rec.bytes;
        uint8_t* tiled = malloc(rec.size_bytes);
        uint8_t* linear = malloc(linear_size);
        if (fread(tiled, 1, rec.size_bytes, f) != rec.size_bytes || fread(linear, 1, linear_size, f) != linear_size)
            return 2;
        fclose(f);

        uint64_t vk_size = 0;
        int64_t m = readback(&rec, modifier_for(rec.layout), tiled, linear, &vk_size);
        uint64_t n = (uint64_t)rec.width * rec.height;
        if (m == -2)
        {
            ++unsupported;
            printf("%s modifier 0x%llx not offered by the driver for this format\n", names[i], (unsigned long long)modifier_for(rec.layout));
        }
        else if (m < 0)
        {
            ++failed;
            printf("%s setup failed (%lld)\n", names[i], (long long)m);
        }
        else
        {
            ++tested;
            elements += n;
            mismatched_total += (uint64_t)m;
            if (m == 0)
                ++equal;
            printf("%s xg-size=%llu vk-size=%llu row-pitch=%u mismatched=%lld of %llu\n", names[i], (unsigned long long)rec.size_bytes,
                (unsigned long long)vk_size, rec.row_pitch_bytes, (long long)m, (unsigned long long)n);
        }
        if (rec.layout == 0x109 || rec.layout == 0x10a)
        {
            struct record swapped = rec;
            swapped.layout = rec.layout == 0x109 ? 0x10a : 0x109;
            int64_t c = readback(&swapped, modifier_for(swapped.layout), tiled, linear, &vk_size);
            if (c >= 0)
            {
                ++controls;
                if (c > 0)
                    ++controls_caught;
                printf("%s control: read as 0x%x, mismatched=%lld of %llu\n", names[i], swapped.layout, (long long)c, (unsigned long long)n);
            }
        }
        free(tiled);
        free(linear);
        free(names[i]);
    }
    printf("summary records=%d gpu-tested=%u gpu-equal=%u elements=%llu mismatched=%llu unsupported=%u failed=%u controls=%u controls-caught=%u\n",
        count, tested, equal, (unsigned long long)elements, (unsigned long long)mismatched_total, unsupported, failed, controls, controls_caught);
    return (failed == 0 && mismatched_total == 0 && tested > 0) ? 0 : 1;
}

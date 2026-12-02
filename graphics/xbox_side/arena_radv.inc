using sk_vk_result = int32_t;
using sk_vk_device_size = uint64_t;
using sk_vk_flags = uint32_t;

constexpr uint32_t SK_VK_STRUCTURE_TYPE_APPLICATION_INFO = 0u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO = 2u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO = 3u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO = 5u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO = 1000072002u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR = 1000271000u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR = 1000271001u;
constexpr uint32_t SK_VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV = 1000999001u;
constexpr uint32_t SK_VK_MEMORY_ALIAS_SPACE_BIT_RADV = 0x80000000u;
constexpr uint32_t SK_VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT = 0x2u;
constexpr uint32_t SK_VK_MEMORY_PROPERTY_HOST_VISIBLE = 0x2u;
constexpr uint32_t SK_VK_MEMORY_PROPERTY_HOST_COHERENT = 0x4u;
constexpr uint32_t SK_VK_API_1_4 = (1u << 22) | (4u << 12);
constexpr uint32_t SK_VK_VENDOR_AMD = 0x1002u;
constexpr uint32_t SK_VK_PHYSICAL_DEVICE_TYPE_DISCRETE = 2u;
constexpr uint32_t SK_VK_MAX_MEMORY_TYPES = 32u;
constexpr uint32_t SK_VK_MAX_MEMORY_HEAPS = 16u;

struct SkVkApplicationInfo
{
    uint32_t sType;
    const void* pNext;
    const char* pApplicationName;
    uint32_t applicationVersion;
    const char* pEngineName;
    uint32_t engineVersion;
    uint32_t apiVersion;
};

struct SkVkInstanceCreateInfo
{
    uint32_t sType;
    const void* pNext;
    uint32_t flags;
    const SkVkApplicationInfo* pApplicationInfo;
    uint32_t enabledLayerCount;
    const char* const* ppEnabledLayerNames;
    uint32_t enabledExtensionCount;
    const char* const* ppEnabledExtensionNames;
};

struct SkVkDeviceQueueCreateInfo
{
    uint32_t sType;
    const void* pNext;
    uint32_t flags;
    uint32_t queueFamilyIndex;
    uint32_t queueCount;
    const float* pQueuePriorities;
};

struct SkVkDeviceCreateInfo
{
    uint32_t sType;
    const void* pNext;
    uint32_t flags;
    uint32_t queueCreateInfoCount;
    const SkVkDeviceQueueCreateInfo* pQueueCreateInfos;
    uint32_t enabledLayerCount;
    const char* const* ppEnabledLayerNames;
    uint32_t enabledExtensionCount;
    const char* const* ppEnabledExtensionNames;
    const void* pEnabledFeatures;
};

struct SkVkMemoryAllocateInfo
{
    uint32_t sType;
    const void* pNext;
    sk_vk_device_size allocationSize;
    uint32_t memoryTypeIndex;
};

struct SkVkExportMemoryAllocateInfo
{
    uint32_t sType;
    const void* pNext;
    uint32_t handleTypes;
};

struct SkVkMemoryMapInfoKHR
{
    uint32_t sType;
    const void* pNext;
    sk_vk_flags flags;
    void* memory;
    sk_vk_device_size offset;
    sk_vk_device_size size;
};

struct SkVkMemoryUnmapInfoKHR
{
    uint32_t sType;
    const void* pNext;
    sk_vk_flags flags;
    void* memory;
};

struct SkVkMemoryAliasInfoRADV
{
    uint32_t sType;
    const void* pNext;
    void* pAddress;
    sk_vk_device_size size;
    uint32_t protection;
};

struct SkVkPhysicalDeviceProperties
{
    uint32_t apiVersion;
    uint32_t driverVersion;
    uint32_t vendorID;
    uint32_t deviceID;
    uint32_t deviceType;
    char deviceName[256];
    uint32_t pipelineCacheUUID[16];
    uint8_t limitsAndSparse[1024];
};

struct SkVkMemoryType
{
    uint32_t propertyFlags;
    uint32_t heapIndex;
};

struct SkVkMemoryHeap
{
    sk_vk_device_size size;
    uint32_t flags;
};

struct SkVkPhysicalDeviceMemoryProperties
{
    uint32_t memoryTypeCount;
    SkVkMemoryType memoryTypes[SK_VK_MAX_MEMORY_TYPES];
    uint32_t memoryHeapCount;
    SkVkMemoryHeap memoryHeaps[SK_VK_MAX_MEMORY_HEAPS];
};

using sk_pfn_vkCreateInstance = sk_vk_result(__stdcall*)(const SkVkInstanceCreateInfo*, const void*, void**);
using sk_pfn_vkEnumeratePhysicalDevices = sk_vk_result(__stdcall*)(void*, uint32_t*, void**);
using sk_pfn_vkGetPhysicalDeviceProperties = void(__stdcall*)(void*, SkVkPhysicalDeviceProperties*);
using sk_pfn_vkGetPhysicalDeviceMemoryProperties = void(__stdcall*)(void*, SkVkPhysicalDeviceMemoryProperties*);
using sk_pfn_vkCreateDevice = sk_vk_result(__stdcall*)(void*, const SkVkDeviceCreateInfo*, const void*, void**);
using sk_pfn_vkAllocateMemory = sk_vk_result(__stdcall*)(void*, const SkVkMemoryAllocateInfo*, const void*, void**);
using sk_pfn_vkFreeMemory = void(__stdcall*)(void*, void*);
using sk_pfn_vkMapMemory = sk_vk_result(__stdcall*)(void*, void*, sk_vk_device_size, sk_vk_device_size, sk_vk_flags, void**);
using sk_pfn_vkMapMemory2 = sk_vk_result(__stdcall*)(void*, const SkVkMemoryMapInfoKHR*, void**);
using sk_pfn_vkUnmapMemory2 = sk_vk_result(__stdcall*)(void*, const SkVkMemoryUnmapInfoKHR*);

static struct SkRadvIdentity
{
    void* library = nullptr;
    void* instance = nullptr;
    void* device = nullptr;
    void* anchorMemory = nullptr;
    uint32_t hostMemoryType = 0;
    sk_pfn_vkCreateInstance createInstance = nullptr;
    sk_pfn_vkEnumeratePhysicalDevices enumerateDevices = nullptr;
    sk_pfn_vkGetPhysicalDeviceProperties getProperties = nullptr;
    sk_pfn_vkGetPhysicalDeviceMemoryProperties getMemoryProperties = nullptr;
    sk_pfn_vkCreateDevice createDevice = nullptr;
    sk_pfn_vkAllocateMemory allocateMemory = nullptr;
    sk_pfn_vkFreeMemory freeMemory = nullptr;
    sk_pfn_vkMapMemory mapMemory = nullptr;
    sk_pfn_vkMapMemory2 mapMemory2 = nullptr;
    sk_pfn_vkUnmapMemory2 unmapMemory2 = nullptr;
    bool ready = false;
    bool failed = false;

    void* symbol(const char* name) const
    {
        void* p = reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(library), name));
        return p;
    }
} sk_radv;

static uint64_t sk_radv_identity_base;
static uint64_t sk_radv_identity_size;
static uint64_t sk_radv_identity_unaligned_base;
static volatile LONG sk_radv_identity_window_taken;
static volatile LONG sk_radv_identity_cover_noted;

static bool sk_radv_identity_enabled(void)
{
    static int state = -1;
    if (state < 0)
        state = GetEnvironmentVariableA("SK_RADV_IDENTITY", nullptr, 0) > 0 ? 1 : 0;
    return state != 0;
}

static bool sk_radv_identity_init(void)
{
    if (sk_radv.ready)
        return true;
    if (sk_radv.failed)
        return false;
    sk_radv.library = reinterpret_cast<void*>(LoadLibraryA("vulkan-1.dll"));
    if (!sk_radv.library)
    {
        sk_xbox_log("radv identity: vulkan-1.dll could not be loaded, identity off");
        sk_radv.failed = true;
        return false;
    }
    sk_radv.createInstance = reinterpret_cast<sk_pfn_vkCreateInstance>(sk_radv.symbol("vkCreateInstance"));
    sk_radv.enumerateDevices = reinterpret_cast<sk_pfn_vkEnumeratePhysicalDevices>(sk_radv.symbol("vkEnumeratePhysicalDevices"));
    sk_radv.getProperties = reinterpret_cast<sk_pfn_vkGetPhysicalDeviceProperties>(sk_radv.symbol("vkGetPhysicalDeviceProperties"));
    sk_radv.getMemoryProperties = reinterpret_cast<sk_pfn_vkGetPhysicalDeviceMemoryProperties>(sk_radv.symbol("vkGetPhysicalDeviceMemoryProperties"));
    sk_radv.createDevice = reinterpret_cast<sk_pfn_vkCreateDevice>(sk_radv.symbol("vkCreateDevice"));
    sk_radv.allocateMemory = reinterpret_cast<sk_pfn_vkAllocateMemory>(sk_radv.symbol("vkAllocateMemory"));
    sk_radv.freeMemory = reinterpret_cast<sk_pfn_vkFreeMemory>(sk_radv.symbol("vkFreeMemory"));
    sk_radv.mapMemory = reinterpret_cast<sk_pfn_vkMapMemory>(sk_radv.symbol("vkMapMemory"));
    sk_radv.mapMemory2 = reinterpret_cast<sk_pfn_vkMapMemory2>(sk_radv.symbol("vkMapMemory2"));
    sk_radv.unmapMemory2 = reinterpret_cast<sk_pfn_vkUnmapMemory2>(sk_radv.symbol("vkUnmapMemory2"));
    if (!sk_radv.createInstance || !sk_radv.enumerateDevices || !sk_radv.getProperties || !sk_radv.getMemoryProperties ||
        !sk_radv.createDevice || !sk_radv.allocateMemory || !sk_radv.freeMemory || !sk_radv.mapMemory || !sk_radv.mapMemory2)
    {
        sk_xbox_log("radv identity: the Vulkan entry points are missing, identity off");
        sk_radv.failed = true;
        return false;
    }
    SkVkApplicationInfo app = {};
    app.sType = SK_VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = SK_VK_API_1_4;
    SkVkInstanceCreateInfo ici = {};
    ici.sType = SK_VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    if (sk_radv.createInstance(&ici, nullptr, &sk_radv.instance) != 0)
    {
        sk_xbox_log("radv identity: vkCreateInstance failed, identity off");
        sk_radv.failed = true;
        return false;
    }
    uint32_t count = 8;
    void* devices[8] = {};
    sk_radv.enumerateDevices(sk_radv.instance, &count, devices);
    void* phy = nullptr;
    for (uint32_t i = 0; i < count; ++i)
    {
        SkVkPhysicalDeviceProperties props = {};
        sk_radv.getProperties(devices[i], &props);
        if (props.vendorID == SK_VK_VENDOR_AMD && props.deviceType == SK_VK_PHYSICAL_DEVICE_TYPE_DISCRETE)
        {
            phy = devices[i];
            break;
        }
    }
    if (!phy)
    {
        sk_xbox_log("radv identity: no AMD discrete device, identity off");
        sk_radv.failed = true;
        return false;
    }
    SkVkPhysicalDeviceMemoryProperties mp = {};
    sk_radv.getMemoryProperties(phy, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount && i < SK_VK_MAX_MEMORY_TYPES; ++i)
    {
        if ((mp.memoryTypes[i].propertyFlags & (SK_VK_MEMORY_PROPERTY_HOST_VISIBLE | SK_VK_MEMORY_PROPERTY_HOST_COHERENT)) ==
            (SK_VK_MEMORY_PROPERTY_HOST_VISIBLE | SK_VK_MEMORY_PROPERTY_HOST_COHERENT))
        {
            sk_radv.hostMemoryType = i;
            break;
        }
    }
    static const char* const deviceExtensions[] = {"VK_KHR_external_memory_win32"};
    SkVkDeviceQueueCreateInfo qci = {};
    qci.sType = SK_VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = 0;
    qci.queueCount = 1;
    float priority = 1.0f;
    qci.pQueuePriorities = &priority;
    SkVkDeviceCreateInfo dci = {};
    dci.sType = SK_VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = deviceExtensions;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    if (sk_radv.createDevice(phy, &dci, nullptr, &sk_radv.device) != 0)
    {
        sk_xbox_log("radv identity: vkCreateDevice failed, identity off");
        sk_radv.failed = true;
        return false;
    }
    SkVkExportMemoryAllocateInfo exp = {};
    exp.sType = SK_VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
    exp.handleTypes = SK_VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    SkVkMemoryAllocateInfo mai = {};
    mai.sType = SK_VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.pNext = &exp;
    mai.allocationSize = 0x10000;
    mai.memoryTypeIndex = sk_radv.hostMemoryType;
    if (sk_radv.allocateMemory(sk_radv.device, &mai, nullptr, &sk_radv.anchorMemory) != 0)
    {
        sk_xbox_log("radv identity: the anchor allocation failed, identity off");
        sk_radv.failed = true;
        return false;
    }
    sk_radv.ready = true;
    return true;
}

static bool sk_radv_identity_declare(uint64_t base, uint64_t size)
{
    SkVkMemoryAliasInfoRADV alias = {};
    alias.sType = SK_VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV;
    alias.pAddress = reinterpret_cast<void*>(base);
    alias.protection = SK_VK_MEMORY_ALIAS_SPACE_BIT_RADV;
    SkVkMemoryMapInfoKHR mi = {};
    mi.sType = SK_VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
    mi.pNext = &alias;
    mi.memory = sk_radv.anchorMemory;
    mi.size = size;
    void* shown = nullptr;
    if (sk_radv.mapMemory2(sk_radv.device, &mi, &shown) != 0)
        return false;
    return shown == reinterpret_cast<void*>(base);
}

static bool sk_radv_identity_show(void* memory, uint64_t base, uint64_t size)
{
    SkVkMemoryAliasInfoRADV alias = {};
    alias.sType = SK_VK_STRUCTURE_TYPE_MEMORY_ALIAS_INFO_RADV;
    alias.pAddress = reinterpret_cast<void*>(base);
    alias.protection = 0x3u;
    SkVkMemoryMapInfoKHR mi = {};
    mi.sType = SK_VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
    mi.pNext = &alias;
    mi.memory = memory;
    mi.size = size;
    void* shown = nullptr;
    if (sk_radv.mapMemory2(sk_radv.device, &mi, &shown) != 0)
        return false;
    return shown == reinterpret_cast<void*>(base);
}

static uint64_t sk_radv_identity_fold_at(const void* memory, size_t bytes)
{
    const volatile uint64_t* words = static_cast<const volatile uint64_t*>(memory);
    uint64_t sum = 0;
    uint64_t mix = 0;
    const size_t count = bytes / sizeof(uint64_t);
    for (size_t i = 0; i < count; ++i)
    {
        const uint64_t v = words[i];
        sum += v;
        mix ^= v + i;
    }
    return sum * 0x100000001b3ull ^ mix;
}

static uint64_t sk_radv_identity_fold(uint64_t base, uint64_t size)
{
    return sk_radv_identity_fold_at(reinterpret_cast<const void*>(base), static_cast<size_t>(size));
}

static bool sk_radv_identity_sample_matches(uint64_t base, const void* copy, uint64_t size)
{
    const uint64_t stride = 0x100000;
    const size_t window = 0x1000;
    const volatile unsigned char* title = reinterpret_cast<const volatile unsigned char*>(base);
    const volatile unsigned char* copied = static_cast<const volatile unsigned char*>(copy);
    for (uint64_t offset = 0; offset < size; offset += stride)
    {
        const size_t bytes = static_cast<size_t>(size - offset < window ? size - offset : window);
        const size_t words = bytes / sizeof(uint64_t);
        const volatile uint64_t* title_words = reinterpret_cast<const volatile uint64_t*>(title + offset);
        const volatile uint64_t* copied_words = reinterpret_cast<const volatile uint64_t*>(copied + offset);
        for (size_t i = 0; i < words; ++i)
        {
            if (title_words[i] != copied_words[i])
                return false;
        }
        for (size_t i = words * sizeof(uint64_t); i < bytes; ++i)
        {
            if (title[offset + i] != copied[offset + i])
                return false;
        }
        if (size - offset <= stride)
            break;
    }
    return true;
}

struct sk_radv_copy_span
{
    void* destination;
    const void* source;
    size_t bytes;
};

static DWORD WINAPI sk_radv_copy_worker(void* arg)
{
    sk_radv_copy_span* span = static_cast<sk_radv_copy_span*>(arg);
    memcpy(span->destination, span->source, span->bytes);
    return 0;
}

static void sk_radv_identity_copy(void* destination, const void* source, size_t bytes)
{
    const int workers = 7;
    const size_t chunk = (bytes / (size_t)(workers + 1)) & ~static_cast<size_t>(0xfffff);
    if (!chunk)
    {
        memcpy(destination, source, bytes);
        return;
    }
    sk_radv_copy_span spans[workers];
    HANDLE handles[workers];
    int started = 0;
    for (int i = 0; i < workers; ++i)
    {
        spans[i].destination = static_cast<char*>(destination) + chunk * (size_t)(i + 1);
        spans[i].source = static_cast<const char*>(source) + chunk * (size_t)(i + 1);
        spans[i].bytes = chunk;
        handles[i] = CreateThread(nullptr, 0, sk_radv_copy_worker, &spans[i], 0, nullptr);
        started += handles[i] ? 1 : 0;
    }
    memcpy(destination, source, chunk);
    for (int i = 0; i < workers; ++i)
    {
        if (!handles[i])
            continue;
        WaitForSingleObject(handles[i], INFINITE);
        CloseHandle(handles[i]);
    }
    if (started != workers)
    {
        for (int i = 0; i < workers; ++i)
            if (!handles[i])
                memcpy(spans[i].destination, spans[i].source, spans[i].bytes);
    }
    const size_t done = chunk * (size_t)(workers + 1);
    if (done < bytes)
        memcpy(static_cast<char*>(destination) + done, static_cast<const char*>(source) + done, bytes - done);
}

static unsigned sk_radv_ms_since(const LARGE_INTEGER* since)
{
    LARGE_INTEGER now;
    LARGE_INTEGER freq;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&freq);
    if (!freq.QuadPart)
        return 0;
    return static_cast<unsigned>((now.QuadPart - since->QuadPart) * 1000 / freq.QuadPart);
}

static void sk_radv_identity_unmap_staging(void* memory)
{
    if (!sk_radv.unmapMemory2)
        return;
    SkVkMemoryUnmapInfoKHR unmap = {};
    unmap.sType = SK_VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR;
    unmap.memory = memory;
    sk_radv.unmapMemory2(sk_radv.device, &unmap);
}

static bool sk_radv_identity_window_setup(uint64_t base, uint64_t size)
{
    if (!sk_radv_identity_enabled())
        return false;
    if (base & 0x1fffff)
    {
        if (sk_radv_identity_unaligned_base != base)
        {
            sk_radv_identity_unaligned_base = base;
            char line[220];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "radv identity: window base 0x%llx is not 2 MiB aligned, the window stays on the plain heap import",
                (unsigned long long)base);
            if (n > 0)
                sk_xbox_log(line);
        }
        return false;
    }
    if (InterlockedExchange(&sk_radv_identity_window_taken, 1))
        return false;
    if (!sk_radv_identity_init())
        return false;
    LARGE_INTEGER started;
    LARGE_INTEGER mark;
    QueryPerformanceCounter(&started);
    QueryPerformanceCounter(&mark);
    void* memory = nullptr;
    void* mapped = nullptr;
    SkVkExportMemoryAllocateInfo exp = {};
    exp.sType = SK_VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
    exp.handleTypes = SK_VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    SkVkMemoryAllocateInfo mai = {};
    mai.sType = SK_VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.pNext = &exp;
    mai.allocationSize = size;
    mai.memoryTypeIndex = sk_radv.hostMemoryType;
    if (sk_radv.allocateMemory(sk_radv.device, &mai, nullptr, &memory) != 0)
    {
        sk_xbox_log("radv identity: the window allocation failed, the window stays on the plain heap import");
        return false;
    }
    const unsigned alloc_ms = sk_radv_ms_since(&mark);
    QueryPerformanceCounter(&mark);
    if (sk_radv.mapMemory(sk_radv.device, memory, 0, size, 0, &mapped) != 0 || !mapped)
    {
        sk_xbox_log("radv identity: the window mapping failed, the window stays on the plain heap import");
        sk_radv.freeMemory(sk_radv.device, memory);
        return false;
    }
    const unsigned map_ms = sk_radv_ms_since(&mark);
    QueryPerformanceCounter(&mark);
    const uint64_t fold_before = sk_radv_identity_fold(base, size);
    const unsigned before_ms = sk_radv_ms_since(&mark);
    QueryPerformanceCounter(&mark);
    sk_radv_identity_copy(mapped, reinterpret_cast<void*>(base), static_cast<size_t>(size));
    const unsigned copy_ms = sk_radv_ms_since(&mark);
    QueryPerformanceCounter(&mark);
    const bool quiet = sk_radv_identity_fold(base, size) == fold_before;
    const unsigned after_copy_ms = sk_radv_ms_since(&mark);
    if (!quiet)
    {
        sk_xbox_log("radv identity: the window was being written during the copy, the window stays on the plain heap import");
        sk_radv_identity_unmap_staging(memory);
        sk_radv.freeMemory(sk_radv.device, memory);
        return false;
    }
    QueryPerformanceCounter(&mark);
    if (!sk_radv_identity_declare(base, size))
    {
        char line[220];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "radv identity: the space declare at 0x%llx was refused, the window stays on the plain heap import",
            (unsigned long long)base);
        if (n > 0)
            sk_xbox_log(line);
        sk_radv_identity_unmap_staging(memory);
        sk_radv.freeMemory(sk_radv.device, memory);
        return false;
    }
    const unsigned declare_ms = sk_radv_ms_since(&mark);
    QueryPerformanceCounter(&mark);
    const bool copy_matches = sk_radv_identity_sample_matches(base, mapped, size);
    const unsigned sample_ms = sk_radv_ms_since(&mark);
    sk_radv_identity_unmap_staging(memory);
    if (!copy_matches)
    {
        sk_xbox_log("radv identity: the sampled window pages differ from the copy before the show, identity refused and the window stays on the plain heap import");
        sk_radv.freeMemory(sk_radv.device, memory);
        return false;
    }
    QueryPerformanceCounter(&mark);
    if (!sk_radv_identity_show(memory, base, size))
    {
        char line[260];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "radv identity: the window show at 0x%llx was refused after the alias space was declared, the title's mapping at the window base is the anchor mapping now",
            (unsigned long long)base);
        if (n > 0)
            sk_xbox_log(line);
        sk_radv.freeMemory(sk_radv.device, memory);
        return false;
    }
    const unsigned show_ms = sk_radv_ms_since(&mark);
    sk_radv_identity_base = base;
    sk_radv_identity_size = size;
    char line[320];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "radv identity: window 0x%llx+0x%llx backed by the shown allocation and declared as the alias space in %u ms (alloc %u, map %u, fold %u, copy %u, fold %u, declare %u, sample %u, show %u)",
        (unsigned long long)base, (unsigned long long)size, sk_radv_ms_since(&started),
        alloc_ms, map_ms, before_ms, copy_ms, after_copy_ms, declare_ms, sample_ms, show_ms);
    if (n > 0)
        sk_xbox_log(line);
    return true;
}

static void sk_radv_identity_note_cover(uint64_t base, uint64_t pc_va)
{
    if (!sk_radv_identity_size || base < sk_radv_identity_base || base >= sk_radv_identity_base + sk_radv_identity_size)
        return;
    if (InterlockedExchange(&sk_radv_identity_cover_noted, 1))
        return;
    char line[260];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "unified memory: the card reads and writes title memory where the title has it (gpu=0x%llx base=0x%llx identity=%d)",
        (unsigned long long)pc_va, (unsigned long long)base, pc_va == base ? 1 : 0);
    if (n > 0)
        sk_xbox_log(line);
}

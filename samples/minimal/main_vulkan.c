/* MLDN minimal sample, Vulkan (C99): runs the demo scene through nr_mldn.dll the way a Vulkan game integrates it.

       sample_vulkan [--scene mirror_semigloss.mldnscene] [--out dir] [--upscaler none|display|fsr|fsr4] [--adapter N]
                     [--raw file] [--compare file] [--set key=value] [--validation] [--scale 1|2]
                     [--profile] [--model default|perf|quality|F|M.m.p] [--repeat N]
                     [--switch-model SPEC --switch-at N]

   The integration, in order: mldnVkGetDeviceRequirements before the device exists (its extensions and features go
   into vkCreateDevice), a context on the device, then per frame the inputs as the game's images (their own formats,
   in SHADER_READ_ONLY_OPTIMAL, last read by a compute shader) and mldnDispatch into the frame's command buffer, which
   writes the game's output image. The sample reads that image back.

   With --upscaler none (render resolution) every frame is scored against the scene's converged reference; the noisy
   input's score is the baseline. fsr: FSR 3.1; fsr4: FSR 4 where the GPU has it, the newest FSR otherwise
   (FidelityFX's Vulkan loader, amd_fidelityfx_loader_vk.dll and amd_fidelityfx_upscaler_vk.dll next to the sample or
   nr_mldn.dll; amd_fidelityfx_vk.dll for FSR 3.1 alone). Writes PNGs of frames 0, 7 and the last. --raw: every frame's output as float RGB.
   --compare: another run's --raw file (sample_d3d12's, say): each frame's relative L2 distance and largest
   difference from it. --set: an SDK setting before the first frame (repeatable). --validation: the Khronos
   validation layer, its messages printed and counted. --scale: the display size for the display stage and FSR (default
   twice the render size; 1 = native, as a title running at its output resolution). --profile: per-stage GPU times
   (MlDnVkProfiler, mldnGetProfileStages; profile.h). Scenes without a reference plane (capture_to_scene.py from a
   capture at a reduced render size) are not scored. --repeat: every frame dispatched N times back to back (only the last
   profiled): the GPU stays busy as in a game; the history advances N times a frame (compare runs of the same N).
   --switch-model: mldnSetModel to another model before frame --switch-at (default the middle frame), as a menu does
   while the game runs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <vulkan/vulkan.h>

#include "nr_mldn.h"
#include "nr_mldn_vulkan.h"

#include "image_out.h"
#include "profile.h"
#include "model_arg.h"
#include "scene.h"

#define VK_CHECK(call, what)                                \
    do                                                      \
    {                                                       \
        VkResult vr_ = (call);                              \
        if (vr_ != VK_SUCCESS)                              \
        {                                                   \
            printf("%s failed: VkResult %d\n", what, vr_);  \
            return 1;                                       \
        }                                                   \
    } while (0)

static int gValidationErrors = 0, gValidationWarnings = 0;

static void MLDN_CALL on_log(void* user, uint32_t level, const char* message)
{
    static const char* names[] = { "error", "warning", "info", "debug" };
    (void)user;
    printf("  [mldn %s] %s\n", level < 4 ? names[level] : "?", message);
}

static VKAPI_ATTR VkBool32 VKAPI_CALL on_validation(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                    VkDebugUtilsMessageTypeFlagsEXT type,
                                                    const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
{
    (void)type;
    (void)user;
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        ++gValidationErrors;
    else
        ++gValidationWarnings;
    if (gValidationErrors + gValidationWarnings <= 40)
        printf("  [validation] %s\n", data->pMessage);
    return VK_FALSE;
}

/* The scene's texture formats (DXGI) as Vulkan formats. */
static VkFormat vk_format(uint32_t dxgi)
{
    switch (dxgi)
    {
    case 10: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case 28: return VK_FORMAT_R8G8B8A8_UNORM;
    case 34: return VK_FORMAT_R16G16_SFLOAT;
    case 41: return VK_FORMAT_R32_SFLOAT;
    case 54: return VK_FORMAT_R16_SFLOAT;
    case 61: return VK_FORMAT_R8_UNORM;
    default: return VK_FORMAT_UNDEFINED;
    }
}

typedef struct Gpu
{
    VkPhysicalDevice physical;
    VkDevice device;
    VkPhysicalDeviceMemoryProperties memory;
} Gpu;

static int memory_type(const Gpu* g, uint32_t bits, VkMemoryPropertyFlags want)
{
    uint32_t i;
    for (i = 0; i < g->memory.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (g->memory.memoryTypes[i].propertyFlags & want) == want)
            return (int)i;
    return -1;
}

static int create_buffer(const Gpu* g, VkDeviceSize bytes, VkBufferUsageFlags usage, VkMemoryPropertyFlags want,
                         VkBuffer* buffer, VkDeviceMemory* memory)
{
    VkBufferCreateInfo bi;
    VkMemoryRequirements req;
    VkMemoryAllocateInfo ai;
    int type;
    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size = bytes;
    bi.usage = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(g->device, &bi, NULL, buffer) != VK_SUCCESS)
        return 1;
    vkGetBufferMemoryRequirements(g->device, *buffer, &req);
    type = memory_type(g, req.memoryTypeBits, want);
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = (uint32_t)type;
    if (type < 0 || vkAllocateMemory(g->device, &ai, NULL, memory) != VK_SUCCESS)
        return 1;
    return vkBindBufferMemory(g->device, *buffer, *memory, 0) != VK_SUCCESS;
}

static int create_image(const Gpu* g, uint32_t width, uint32_t height, VkFormat format, VkImageUsageFlags usage,
                        VkImage* image, VkDeviceMemory* memory)
{
    VkImageCreateInfo ii;
    VkMemoryRequirements req;
    VkMemoryAllocateInfo ai;
    int type;
    memset(&ii, 0, sizeof(ii));
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = format;
    ii.extent.width = width;
    ii.extent.height = height;
    ii.extent.depth = 1;
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = usage;
    ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(g->device, &ii, NULL, image) != VK_SUCCESS)
        return 1;
    vkGetImageMemoryRequirements(g->device, *image, &req);
    type = memory_type(g, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = (uint32_t)type;
    if (type < 0 || vkAllocateMemory(g->device, &ai, NULL, memory) != VK_SUCCESS)
        return 1;
    return vkBindImageMemory(g->device, *image, *memory, 0) != VK_SUCCESS;
}

static void image_barrier(VkCommandBuffer cb, VkImage image, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                          VkImageLayout from, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, VkImageLayout to)
{
    VkImageMemoryBarrier2 b;
    VkDependencyInfo di;
    memset(&b, 0, sizeof(b));
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;
    memset(&di, 0, sizeof(di));
    di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    di.imageMemoryBarrierCount = 1;
    di.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &di);
}

/* RGBA16F rows (pitch in bytes) into tight float RGB. */
static void read_rgba16f(const uint8_t* src, size_t pitch, uint32_t width, uint32_t height, float* rgb)
{
    uint32_t x, y;
    for (y = 0; y < height; ++y)
    {
        const uint16_t* row = (const uint16_t*)(src + pitch * y);
        for (x = 0; x < width; ++x)
        {
            float* o = rgb + ((size_t)y * width + x) * 3;
            o[0] = half_to_float(row[x * 4 + 0]);
            o[1] = half_to_float(row[x * 4 + 1]);
            o[2] = half_to_float(row[x * 4 + 2]);
        }
    }
}

int main(int argc, char** argv)
{
    const char* scenePath = "mirror_semigloss.mldnscene";
    const char* outDir = ".";
    const char* rawPath = NULL;
    const char* comparePath = NULL;
    const char* sets[16];
    int setCount = 0, adapter = -1, display = 0, fsr = 0, validation = 0, profile = 0, repeat = 1, rep, refPlane, i;
    int switchModel = 0, switchAt = -1;
    MlDnModelSelector switchSel = { 0, 0 };
    uint32_t scale = 2;
    VkQueryPool queries = VK_NULL_HANDLE;
    double ticksPerMs = 1.0;
    static Profile prof;
    const char* extensions[32];   /* the device's, as created (MlDnVkDevice.enabledExtensions) */
    uint32_t extensionCount = 0;
    MLDN_INIT(MlDnVkDeviceRequirements, MLDN_STYPE_VK_DEVICE_REQUIREMENTS, req);
    Scene scene;
    Gpu g;
    VkInstance vk = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    uint32_t queueFamily = 0, inputCount = 0, outW, outH, t, k;
    VkQueue queue;
    VkCommandPool pool;
    VkCommandBuffer cb;
    VkFence fence;
    VkImage images[SCENE_MAX_PLANES];
    VkDeviceMemory imageMemory[SCENE_MAX_PLANES];
    VkDeviceSize uploadOffset[SCENE_MAX_PLANES], uploadBytes = 0;
    VkBuffer upload, readback;
    VkDeviceMemory uploadMemory, readbackMemory;
    VkImage output;
    VkDeviceMemory outputMemory;
    uint8_t *uploadPtr = NULL, *readbackPtr = NULL;
    int inputPlane[SCENE_MAX_PLANES];
    MlDnInstance instance = NULL;
    MlDnContext context = NULL;
    MlDnModelSelector modelSel = { 0u, MLDN_MODEL_AUTO_DEFAULT };
    MlDnResult r;
    float *outRgb, *refRgb, *inRgb, *otherRgb = NULL;
    double sumOut = 0.0, sumIn = 0.0, worstCompare = 0.0;
    FILE* raw = NULL;
    FILE* compare = NULL;

    setvbuf(stdout, NULL, _IONBF, 0);   /* every line out even if the process dies */
    memset(images, 0, sizeof(images));
    for (i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--scene") && i + 1 < argc)
            scenePath = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc)
            outDir = argv[++i];
        else if (!strcmp(argv[i], "--raw") && i + 1 < argc)
            rawPath = argv[++i];
        else if (!strcmp(argv[i], "--compare") && i + 1 < argc)
            comparePath = argv[++i];
        else if (!strcmp(argv[i], "--set") && i + 1 < argc && setCount < 16)
            sets[setCount++] = argv[++i];
        else if (!strcmp(argv[i], "--adapter") && i + 1 < argc)
            adapter = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--upscaler") && i + 1 < argc)
        {
            const char* u = argv[++i];
            display = strcmp(u, "none") != 0;   /* display stage or FSR: twice the render size */
            fsr = !strcmp(u, "fsr") ? 3 : !strcmp(u, "fsr4") ? 4 : 0;
        }
        else if (!strcmp(argv[i], "--validation"))
            validation = 1;
        else if (!strcmp(argv[i], "--model") && i + 1 < argc)
        {
            if (model_arg_parse(argv[++i], &modelSel))
                return 1;
        }
        else if (!strcmp(argv[i], "--switch-model") && i + 1 < argc)
        {
            if (model_arg_parse(argv[++i], &switchSel))
                return 1;
            switchModel = 1;
        }
        else if (!strcmp(argv[i], "--switch-at") && i + 1 < argc)
            switchAt = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--profile"))
            profile = 1;
        else if (!strcmp(argv[i], "--repeat") && i + 1 < argc)
            repeat = atoi(argv[++i]) > 1 ? atoi(argv[i]) : 1;
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc)
            scale = (uint32_t)atoi(argv[++i]) == 1 ? 1u : 2u;
    }
    if (scene_load(&scene, scenePath))
        return 1;
    printf("scene %s: %ux%u, %u frames\n", scenePath, scene.width, scene.height, scene.frameCount);
    outW = display ? scene.width * scale : scene.width;
    outH = display ? scene.height * scale : scene.height;
    refPlane = scene_plane(&scene, 0);

    /* ---- The game's instance and physical device (the first NVIDIA one, or --adapter N). */
    {
        VkApplicationInfo app;
        VkInstanceCreateInfo ici;
        const char* layers[] = { "VK_LAYER_KHRONOS_validation" };
        const char* instanceExtensions[] = { VK_EXT_DEBUG_UTILS_EXTENSION_NAME, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME };
        /* --validation: the layer's synchronization checks too (off by default), for MLDN's barriers. */
        const VkValidationFeatureEnableEXT enables[] = { VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT };
        VkValidationFeaturesEXT features;
        VkPhysicalDevice devices[8];
        uint32_t count = 8, best = 0;
        memset(&app, 0, sizeof(app));
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName = "mldn sample (Vulkan)";
        app.apiVersion = VK_API_VERSION_1_3;
        memset(&ici, 0, sizeof(ici));
        ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = validation ? 1 : 0;
        ici.ppEnabledLayerNames = layers;
        ici.enabledExtensionCount = validation ? 2 : 0;
        ici.ppEnabledExtensionNames = instanceExtensions;
        memset(&features, 0, sizeof(features));
        features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
        features.enabledValidationFeatureCount = 1;
        features.pEnabledValidationFeatures = enables;
        ici.pNext = validation ? &features : NULL;
        VK_CHECK(vkCreateInstance(&ici, NULL, &vk), "vkCreateInstance");
        if (validation)
        {
            VkDebugUtilsMessengerCreateInfoEXT mi;
            PFN_vkCreateDebugUtilsMessengerEXT create =
                (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(vk, "vkCreateDebugUtilsMessengerEXT");
            memset(&mi, 0, sizeof(mi));
            mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
            mi.pfnUserCallback = on_validation;
            if (create)
                create(vk, &mi, NULL, &messenger);
        }
        VK_CHECK(vkEnumeratePhysicalDevices(vk, &count, devices), "vkEnumeratePhysicalDevices");
        for (k = 0; k < count; ++k)
        {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(devices[k], &p);
            if ((adapter >= 0 && (uint32_t)adapter == k) || (adapter < 0 && p.vendorID == 0x10DE))
            {
                best = k;
                break;
            }
        }
        g.physical = devices[best];
        {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(g.physical, &p);
            printf("device: %s (Vulkan %u.%u)\n", p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion),
                   VK_API_VERSION_MINOR(p.apiVersion));
        }
        vkGetPhysicalDeviceMemoryProperties(g.physical, &g.memory);
    }

    /* ---- MLDN's requirements go into the game's device. */
    {
        MLDN_INIT(MlDnInstanceCreateInfo, MLDN_STYPE_INSTANCE_CREATE_INFO, ici);
        VkQueueFamilyProperties families[16];
        uint32_t familyCount = 16;
        float priority = 1.0f;
        VkDeviceQueueCreateInfo qi;
        VkDeviceCreateInfo di;
        VkExtensionProperties* available = NULL;
        uint32_t availableCount = 0, j;
        ici.contractVersion = MLDN_CONTRACT_VERSION;
        ici.appName = "mldn sample (Vulkan)";
        ici.logCallback = on_log;
        r = mldnCreateInstance(&ici, &instance);
        if (r < MLDN_SUCCESS)
        {
            printf("mldnCreateInstance: %d %s\n", r, mldnGetLastError());
            return 1;
        }
        r = mldnVkGetDeviceRequirements(instance, g.physical, &req);
        if (r < MLDN_SUCCESS)
        {
            printf("mldnVkGetDeviceRequirements: %d %s\n", r, mldnGetLastError());
            return 1;
        }
        printf("MLDN needs Vulkan %u.%u,", VK_API_VERSION_MAJOR(req.minApiVersion), VK_API_VERSION_MINOR(req.minApiVersion));
        for (k = 0; k < req.requiredExtensionCount && extensionCount < 32; ++k)
        {
            printf(" %s", req.requiredExtensions[k]);
            extensions[extensionCount++] = req.requiredExtensions[k];
        }
        printf(" and its feature chain;");
        /* The optional extensions: each one the device supports. */
        vkEnumerateDeviceExtensionProperties(g.physical, NULL, &availableCount, NULL);
        available = (VkExtensionProperties*)malloc(sizeof(VkExtensionProperties) * (availableCount ? availableCount : 1));
        vkEnumerateDeviceExtensionProperties(g.physical, NULL, &availableCount, available);
        for (k = 0; k < req.optionalExtensionCount && extensionCount < 32; ++k)
            for (j = 0; j < availableCount; ++j)
                if (!strcmp(available[j].extensionName, req.optionalExtensions[k]))
                {
                    printf(" %s", req.optionalExtensions[k]);
                    extensions[extensionCount++] = req.optionalExtensions[k];
                    break;
                }
        printf(" (optional)\n");
        /* Diagnostic: the runtime's MLDN_VK_SHADER_INFO reads each pipeline's compiled resources (VK_AMD_shader_info). */
        if (getenv("MLDN_VK_SHADER_INFO") && extensionCount < 32)
            for (j = 0; j < availableCount; ++j)
                if (!strcmp(available[j].extensionName, "VK_AMD_shader_info"))
                    extensions[extensionCount++] = "VK_AMD_shader_info";
        vkGetPhysicalDeviceQueueFamilyProperties(g.physical, &familyCount, families);
        for (k = 0; k < familyCount; ++k)
            if (families[k].queueFlags & VK_QUEUE_COMPUTE_BIT)
            {
                queueFamily = k;
                break;
            }
        memset(&qi, 0, sizeof(qi));
        qi.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qi.queueFamilyIndex = queueFamily;
        qi.queueCount = 1;
        qi.pQueuePriorities = &priority;
        memset(&di, 0, sizeof(di));
        di.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        di.pNext = req.requiredFeatures;   /* a game merges these into its own feature chain */
        di.queueCreateInfoCount = 1;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = extensionCount;
        di.ppEnabledExtensionNames = extensions;
        VK_CHECK(vkCreateDevice(g.physical, &di, NULL, &g.device), "vkCreateDevice");
        free(available);
        vkGetDeviceQueue(g.device, queueFamily, 0, &queue);
    }
    {
        VkCommandPoolCreateInfo pi;
        VkCommandBufferAllocateInfo ai;
        VkFenceCreateInfo fi;
        memset(&pi, 0, sizeof(pi));
        pi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pi.queueFamilyIndex = queueFamily;
        VK_CHECK(vkCreateCommandPool(g.device, &pi, NULL, &pool), "command pool");
        memset(&ai, 0, sizeof(ai));
        ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        ai.commandPool = pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1;
        VK_CHECK(vkAllocateCommandBuffers(g.device, &ai, &cb), "command buffer");
        memset(&fi, 0, sizeof(fi));
        fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        VK_CHECK(vkCreateFence(g.device, &fi, NULL, &fence), "fence");
    }
    if (profile)
    {
        /* --profile: the SDK writes its timestamps into this pool (reset at the start of every frame). */
        VkQueryPoolCreateInfo qi;
        VkPhysicalDeviceProperties p;
        memset(&qi, 0, sizeof(qi));
        qi.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qi.queryCount = PROFILE_QUERIES;
        VK_CHECK(vkCreateQueryPool(g.device, &qi, NULL, &queries), "query pool");
        vkGetPhysicalDeviceProperties(g.physical, &p);
        ticksPerMs = 1e6 / (double)p.limits.timestampPeriod;   /* timestampPeriod: ns per tick */
    }

    /* ---- The inputs as the game has them: one image per input, in its own format; one upload buffer per frame. */
    for (k = 0; k < scene.planeCount; ++k)
    {
        const VkFormat f = vk_format(scene.planes[k].dxgiFormat);
        if (!scene.planes[k].inputId)
            continue;
        if (f == VK_FORMAT_UNDEFINED ||
            create_image(&g, scene.width, scene.height, f,
                         VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                         &images[k], &imageMemory[k]))
        {
            printf("cannot create the %s image\n", scene.planes[k].name);
            return 1;
        }
        uploadOffset[k] = uploadBytes;
        uploadBytes += ((VkDeviceSize)scene.width * scene.height * scene.planes[k].bytesPerPixel + 255) & ~(VkDeviceSize)255;
        inputPlane[inputCount++] = (int)k;
    }
    if (create_buffer(&g, uploadBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &upload, &uploadMemory) ||
        create_image(&g, outW, outH, VK_FORMAT_R16G16B16A16_SFLOAT,
                     VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_STORAGE_BIT,
                     &output, &outputMemory) ||
        create_buffer(&g, (VkDeviceSize)outW * outH * 8, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &readback,
                      &readbackMemory))
    {
        printf("buffer / image creation failed\n");
        return 1;
    }
    VK_CHECK(vkMapMemory(g.device, uploadMemory, 0, VK_WHOLE_SIZE, 0, (void**)&uploadPtr), "map upload");
    VK_CHECK(vkMapMemory(g.device, readbackMemory, 0, VK_WHOLE_SIZE, 0, (void**)&readbackPtr), "map readback");

    /* ---- MLDN: the default model, a context for this device and these inputs. */
    {
        MLDN_INIT(MlDnVkDevice, MLDN_STYPE_VK_DEVICE, dev);
        MLDN_INIT(MlDnConventions, MLDN_STYPE_CONVENTIONS, conv);
        MLDN_INIT(MlDnContextCreateInfo, MLDN_STYPE_CONTEXT_CREATE_INFO, cci);
        MLDN_INIT(MlDnNegotiation, MLDN_STYPE_NEGOTIATION, neg);
        MlDnInputDesc inputs[SCENE_MAX_PLANES];
        dev.instance = vk;
        dev.physicalDevice = g.physical;
        dev.device = g.device;
        dev.queueFamilyIndex = queueFamily;
        dev.apiVersion = VK_API_VERSION_1_3;
        dev.getInstanceProcAddr = vkGetInstanceProcAddr;
        /* What the device was created with: MLDN's matrix convolutions run where it has them enabled. */
        dev.enabledExtensionCount = extensionCount;
        dev.enabledExtensions = extensions;
        dev.enabledFeatures = req.requiredFeatures;
        /* The scene's conventions (most are the defaults, spelled out here for the reader). */
        conv.motionUnits = MLDN_MOTION_UNITS_PIXELS;
        conv.motionDirection = MLDN_MOTION_CURRENT_TO_PREVIOUS;
        conv.depthType = MLDN_DEPTH_HARDWARE;
        conv.depthDirection = MLDN_DEPTH_DIRECTION_REVERSED;
        conv.normalsSpace = MLDN_NORMALS_SPACE_WORLD;
        conv.normalsEncoding = MLDN_NORMALS_ENCODING_AUTO;
        conv.roughnessSource = MLDN_ROUGHNESS_SOURCE_TEXTURE;
        conv.roughnessConvention = MLDN_ROUGHNESS_PERCEPTUAL;
        conv.albedoEncoding = MLDN_ALBEDO_LINEAR;
        conv.matrixLayout = MLDN_MATRIX_ROW_MAJOR;
        for (k = 0; k < inputCount; ++k)
        {
            memset(&inputs[k], 0, sizeof(inputs[k]));
            inputs[k].sType = MLDN_STYPE_INPUT_DESC;
            inputs[k].size = sizeof(MlDnInputDesc);
            inputs[k].input = scene.planes[inputPlane[k]].inputId;
        }
        cci.pNext = &conv;
        cci.device = &dev;
        cci.maxRenderSize.width = scene.width;
        cci.maxRenderSize.height = scene.height;
        cci.maxDisplaySize.width = outW;
        cci.maxDisplaySize.height = outH;
        cci.upscalerHint = fsr == 4 ? MLDN_UPSCALER_FSR4
                           : fsr    ? MLDN_UPSCALER_FSR3
                           : display ? MLDN_UPSCALER_MLDN_DISPLAY
                                     : MLDN_UPSCALER_NONE;
        cci.inputCount = inputCount;
        cci.inputs = inputs;
        cci.model = modelSel;
        r = mldnCreateContext(instance, &cci, &context, &neg);
        if (r < MLDN_SUCCESS)
        {
            printf("mldnCreateContext: %d %s\n", r, mldnGetLastError());
            return 1;
        }
        printf("context: model v%u %u.%u.%u, upscaler %s\n", neg.model.family, MLDN_VERSION_MAJOR(neg.model.version),
               MLDN_VERSION_MINOR(neg.model.version), MLDN_VERSION_PATCH(neg.model.version), neg.upscalerName);
        /* Keys marked REQUIRES_RECREATE apply when the model is set again. Setting the model puts its own keys back to
           their defaults, so the settings go in a second time after it. */
        for (int setPass = 0; setPass < (setCount ? 2 : 0); ++setPass)
        {
            if (setPass == 1 && mldnSetModel(context, neg.model, &neg) < MLDN_SUCCESS)
                printf("mldnSetModel: %s\n", mldnGetLastError());
            for (i = 0; i < setCount; ++i)
            {
                char key[128];
                const char* eq = strchr(sets[i], '=');
                size_t n = eq ? (size_t)(eq - sets[i]) : 0;
                if (!eq || n >= sizeof(key))
                    continue;
                memcpy(key, sets[i], n);
                key[n] = 0;
                r = mldnSetSetting(context, key, atof(eq + 1));
                if (setPass == 0 || r < MLDN_SUCCESS)
                    printf("setting %s = %s: %s\n", key, eq + 1, r < MLDN_SUCCESS ? mldnGetLastError() : "ok");
            }
        }
    }

    outRgb = (float*)malloc((size_t)outW * outH * 3 * sizeof(float));
    refRgb = (float*)malloc((size_t)scene.width * scene.height * 3 * sizeof(float));
    inRgb = (float*)malloc((size_t)scene.width * scene.height * 3 * sizeof(float));
    if (rawPath)
        raw = fopen(rawPath, "wb");
    if (comparePath)
    {
        compare = fopen(comparePath, "rb");
        otherRgb = (float*)malloc((size_t)outW * outH * 3 * sizeof(float));
        if (!compare)
            printf("cannot open %s: no comparison\n", comparePath);
    }

    /* ---- The frame loop. */
    for (t = 0; t < scene.frameCount; ++t)
    {
        const SceneFrame* fr = &scene.frames[t];
        MlDnVkImage vkImages[SCENE_MAX_PLANES];
        MlDnFrameInput frameInputs[SCENE_MAX_PLANES];
        VkCommandBufferBeginInfo bi;
        VkSubmitInfo si;
        MLDN_INIT(MlDnVkCommandBuffer, MLDN_STYPE_VK_COMMAND_BUFFER, mcb);
        MLDN_INIT(MlDnVkImage, MLDN_STYPE_VK_IMAGE, out);
        MLDN_INIT(MlDnFrameDesc, MLDN_STYPE_FRAME_DESC, fd);
        MLDN_INIT(MlDnDispatchResult, MLDN_STYPE_DISPATCH_RESULT, result);
        MLDN_INIT(MlDnVkProfiler, MLDN_STYPE_VK_PROFILER, vp);

        memset(&bi, 0, sizeof(bi));
        bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VK_CHECK(vkBeginCommandBuffer(cb, &bi), "begin");
        if (queries)
            vkCmdResetQueryPool(cb, queries, 0, PROFILE_QUERIES);

        /* The game renders its inputs; here they're uploaded, then read by its own compute pass. */
        for (k = 0; k < inputCount; ++k)
        {
            const uint32_t p = (uint32_t)inputPlane[k];
            VkBufferImageCopy region;
            memcpy(uploadPtr + uploadOffset[p], fr->pixels[p],
                   (size_t)scene.width * scene.height * scene.planes[p].bytesPerPixel);
            image_barrier(cb, images[p], VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 0,
                          t ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED,
                          VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            memset(&region, 0, sizeof(region));
            region.bufferOffset = uploadOffset[p];
            region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region.imageSubresource.layerCount = 1;
            region.imageExtent.width = scene.width;
            region.imageExtent.height = scene.height;
            region.imageExtent.depth = 1;
            vkCmdCopyBufferToImage(cb, upload, images[p], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
            image_barrier(cb, images[p], VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                          VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        /* The game's output image: GENERAL, last read by the copy below (the previous frame's readback). */
        if (t == 0)
            image_barrier(cb, output, VK_PIPELINE_STAGE_2_NONE, 0, VK_IMAGE_LAYOUT_UNDEFINED,
                          VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);

        /* MLDN: the frame's inputs and constants, recorded into the game's command buffer. */
        for (k = 0; k < inputCount; ++k)
        {
            const uint32_t p = (uint32_t)inputPlane[k];
            memset(&vkImages[k], 0, sizeof(vkImages[k]));
            vkImages[k].sType = MLDN_STYPE_VK_IMAGE;
            vkImages[k].size = sizeof(MlDnVkImage);
            vkImages[k].image = images[p];
            vkImages[k].format = vk_format(scene.planes[p].dxgiFormat);
            vkImages[k].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            vkImages[k].subresourceRange.levelCount = 1;
            vkImages[k].subresourceRange.layerCount = 1;
            vkImages[k].layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            vkImages[k].stageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            vkImages[k].accessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
            vkImages[k].queueFamilyIndex = queueFamily;
            vkImages[k].extent.width = scene.width;
            vkImages[k].extent.height = scene.height;
            memset(&frameInputs[k], 0, sizeof(frameInputs[k]));
            frameInputs[k].sType = MLDN_STYPE_FRAME_INPUT;
            frameInputs[k].size = sizeof(MlDnFrameInput);
            frameInputs[k].input = scene.planes[p].inputId;
            frameInputs[k].resource = &vkImages[k];
        }
        mcb.commandBuffer = cb;
        out.image = output;
        out.format = VK_FORMAT_R16G16B16A16_SFLOAT;
        out.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        out.subresourceRange.levelCount = 1;
        out.subresourceRange.layerCount = 1;
        out.layout = VK_IMAGE_LAYOUT_GENERAL;
        out.stageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        out.accessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        out.queueFamilyIndex = queueFamily;
        out.extent.width = outW;
        out.extent.height = outH;
        fd.commandList = &mcb;
        fd.renderSize.width = scene.width;
        fd.renderSize.height = scene.height;
        fd.displaySize.width = outW;
        fd.displaySize.height = outH;
        fd.flags = MLDN_FRAME_FLAG_HAS_WORLD_TO_VIEW | MLDN_FRAME_FLAG_HAS_VIEW_TO_CLIP |
                   (t == 0 ? MLDN_FRAME_FLAG_RESET : 0u);
        fd.frameIndex = t;
        fd.jitterX = fr->jitter[0];
        fd.jitterY = fr->jitter[1];
        fd.motionVectorScaleX = 1.0f;
        fd.motionVectorScaleY = 1.0f;
        fd.preExposure = 1.0f;
        memcpy(fd.worldToView, fr->worldToView, sizeof(fd.worldToView));
        memcpy(fd.viewToClip, fr->viewToClip, sizeof(fd.viewToClip));
        fd.inputCount = inputCount;
        fd.inputs = frameInputs;
        fd.output = &out;
        if (queries)
        {
            vp.queryPool = queries;
            vp.capacity = PROFILE_QUERIES;
        }
        if (switchModel && (int)t == (switchAt >= 0 ? switchAt : (int)scene.frameCount / 2))
        {
            MlDnNegotiation sn;
            memset(&sn, 0, sizeof(sn));
            sn.sType = MLDN_STYPE_NEGOTIATION;
            sn.size = sizeof(sn);
            r = mldnSetModel(context, switchSel, &sn);
            if (r < MLDN_SUCCESS)
            {
                printf("frame %u: mldnSetModel %d %s\n", t, r, mldnGetLastError());
                return 1;
            }
            printf("frame %u: model v%u %u.%u.%u, upscaler %s\n", t, sn.model.family, MLDN_VERSION_MAJOR(sn.model.version),
                   MLDN_VERSION_MINOR(sn.model.version), MLDN_VERSION_PATCH(sn.model.version), sn.upscalerName);
        }
        for (rep = 0; rep < repeat; ++rep)   /* --repeat: back to back, the last one profiled */
        {
            fd.pNext = queries && rep == repeat - 1 ? &vp : NULL;
            if (rep > 0)
                fd.flags &= ~(uint32_t)MLDN_FRAME_FLAG_RESET;
            r = mldnDispatch(context, &fd, &result);
            if (r < MLDN_SUCCESS)
            {
                printf("frame %u: mldnDispatch %d %s\n", t, r, mldnGetLastError());
                return 1;
            }
        }

        /* The sample's check: the output read back (MLDN left it visible to this copy). */
        {
            VkBufferImageCopy region;
            VkMemoryBarrier2 m;
            VkDependencyInfo di;
            memset(&region, 0, sizeof(region));
            region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region.imageSubresource.layerCount = 1;
            region.imageExtent.width = outW;
            region.imageExtent.height = outH;
            region.imageExtent.depth = 1;
            vkCmdCopyImageToBuffer(cb, output, VK_IMAGE_LAYOUT_GENERAL, readback, 1, &region);
            memset(&m, 0, sizeof(m));
            m.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            m.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
            m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            m.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
            m.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            memset(&di, 0, sizeof(di));
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
            di.memoryBarrierCount = 1;
            di.pMemoryBarriers = &m;
            vkCmdPipelineBarrier2(cb, &di);
        }
        VK_CHECK(vkEndCommandBuffer(cb), "end");
        memset(&si, 0, sizeof(si));
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cb;
        VK_CHECK(vkQueueSubmit(queue, 1, &si, fence), "submit");
        VK_CHECK(vkWaitForFences(g.device, 1, &fence, VK_TRUE, UINT64_MAX), "the frame");
        VK_CHECK(vkResetFences(g.device, 1, &fence), "fence reset");
        VK_CHECK(vkResetCommandBuffer(cb, 0), "command buffer reset");
        if (queries)
        {
            static uint64_t ticks[PROFILE_QUERIES];
            uint32_t stages = 0;
            if (mldnGetProfileStages(context, &stages, NULL) == MLDN_SUCCESS && stages > 0 &&
                vkGetQueryPoolResults(g.device, queries, 0, stages + 1, sizeof(ticks), ticks, sizeof(uint64_t),
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS)
                profile_add(&prof, context, ticks, ticksPerMs);
        }

        read_rgba16f(readbackPtr, (size_t)outW * 8, outW, outH, outRgb);
        if (raw)
            fwrite(outRgb, sizeof(float), (size_t)outW * outH * 3, raw);
        if (refPlane >= 0)
            read_rgba16f(fr->pixels[refPlane], (size_t)scene.width * 8, scene.width, scene.height, refRgb);
        read_rgba16f(fr->pixels[scene_plane(&scene, MLDN_INPUT_COLOR)], (size_t)scene.width * 8, scene.width,
                     scene.height, inRgb);
        if (!display && refPlane >= 0)
        {
            const double eo = rel_l2(outRgb, refRgb, (size_t)scene.width * scene.height);
            const double ei = rel_l2(inRgb, refRgb, (size_t)scene.width * scene.height);
            sumOut += eo, sumIn += ei;
            printf("frame %2u: %s, relL2 vs reference %.4f (noisy input %.4f)", t,
                   result.upscaler == MLDN_UPSCALER_NONE ? "render resolution" : "upscaled", eo, ei);
        }
        else
            printf("frame %2u: %ux%u (%s)", t, result.outputSize.width, result.outputSize.height,
                   result.upscaler == MLDN_UPSCALER_FSR3   ? "FSR 3"
                   : result.upscaler == MLDN_UPSCALER_FSR4 ? "FSR 4"
                                                           : "display stage");
        if (compare && fread(otherRgb, sizeof(float), (size_t)outW * outH * 3, compare) == (size_t)outW * outH * 3)
        {
            const size_t n = (size_t)outW * outH * 3;
            size_t j, worstAt = 0;
            double worst = 0.0;
            const double e = rel_l2(outRgb, otherRgb, (size_t)outW * outH);
            for (j = 0; j < n; ++j)
                if (fabs((double)outRgb[j] - otherRgb[j]) > worst)
                    worst = fabs((double)outRgb[j] - otherRgb[j]), worstAt = j;
            if (e > worstCompare)
                worstCompare = e;
            printf("; vs %s relL2 %.2e, max |d| %.3g at (%u, %u)", comparePath, e, worst,
                   (unsigned)(worstAt / 3 % outW), (unsigned)(worstAt / 3 / outW));
        }
        printf("\n");

        if (t == 0 || t == 7 || t + 1 == scene.frameCount)
        {
            char path[1024];
            uint8_t* img = (uint8_t*)malloc((size_t)outW * outH * 3);
            tonemap_rgb(outRgb, img, (size_t)outW * outH, 4.0f);
            snprintf(path, sizeof(path), "%s/vulkan_%s_f%02u.png", outDir, fsr ? "fsr" : display ? "display" : "render", t);
            png_write(path, img, outW, outH);
            free(img);
        }
    }
    if (!display && refPlane >= 0)
        printf("mean relL2 vs reference: %.4f (noisy input %.4f)\n", sumOut / scene.frameCount,
               sumIn / scene.frameCount);
    if (compare)
        printf("worst relL2 vs %s: %.2e\n", comparePath, worstCompare);
    if (queries)
        profile_print(&prof, "Vulkan");
    {
        uint64_t bytes = 0;
        if (mldnGetMemoryUsage(context, &bytes) == MLDN_SUCCESS)
            printf("MLDN memory: %.1f MiB\n", (double)bytes / (1024.0 * 1024.0));
    }

    vkDeviceWaitIdle(g.device);
    if (queries)
        vkDestroyQueryPool(g.device, queries, NULL);
    if (raw)
        fclose(raw);
    if (compare)
        fclose(compare);
    mldnDestroyContext(context);
    mldnDestroyInstance(instance);
    free(outRgb);
    free(refRgb);
    free(inRgb);
    free(otherRgb);
    vkDestroyBuffer(g.device, readback, NULL);
    vkFreeMemory(g.device, readbackMemory, NULL);
    vkDestroyImage(g.device, output, NULL);
    vkFreeMemory(g.device, outputMemory, NULL);
    vkDestroyBuffer(g.device, upload, NULL);
    vkFreeMemory(g.device, uploadMemory, NULL);
    for (k = 0; k < scene.planeCount; ++k)
        if (images[k])
        {
            vkDestroyImage(g.device, images[k], NULL);
            vkFreeMemory(g.device, imageMemory[k], NULL);
        }
    vkDestroyFence(g.device, fence, NULL);
    vkDestroyCommandPool(g.device, pool, NULL);
    vkDestroyDevice(g.device, NULL);
    if (messenger)
    {
        PFN_vkDestroyDebugUtilsMessengerEXT destroy =
            (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(vk, "vkDestroyDebugUtilsMessengerEXT");
        if (destroy)
            destroy(vk, messenger, NULL);
        printf("validation: %d errors, %d warnings\n", gValidationErrors, gValidationWarnings);
    }
    vkDestroyInstance(vk, NULL);
    scene_free(&scene);
    return gValidationErrors ? 2 : 0;
}

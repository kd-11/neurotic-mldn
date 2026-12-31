# Integrating the MLDN SDK

`nr_mldn.dll` is a machine-learning denoiser for ray-traced frames. Each frame you give it the noisy colour, a G-buffer
and the camera; it records a denoise and, if you want one, an upscale into your command list. It takes the place of
your denoiser and, when it upscales, of your temporal upscaler.

This guide covers Direct3D 12 and Vulkan on 64-bit Windows, for SDK 0.0.1 (contract `0.1.0`). This is an early
release and later ones may still change the contract: rebuild your integration against the matching headers whenever
you update the DLL.

- [1. What you need](#1-what-you-need)
- [2. Load the DLL](#2-load-the-dll)
- [3. Create a context](#3-create-a-context)
- [4. Dispatch each frame](#4-dispatch-each-frame)
- [5. Choose who upscales](#5-choose-who-upscales)
- [6. Change things at run time](#6-change-things-at-run-time)
- [7. Shut down](#7-shut-down)
- [8. Vulkan](#8-vulkan)
- [Reference: inputs](#reference-inputs)
- [Reference: conventions](#reference-conventions)
- [Reference: errors, memory and profiling](#reference-errors-memory-and-profiling)
- [Checklist](#checklist)
- [Troubleshooting](#troubleshooting)
- [Limits of this release](#limits-of-this-release)

Two complete programs show the whole integration: [main_d3d12.c](../samples/minimal/main_d3d12.c) and
[main_vulkan.c](../samples/minimal/main_vulkan.c).

## 1. What you need

**Your renderer** must be able to provide, at render resolution: noisy linear HDR colour, diffuse and specular albedo,
world-space normals, depth and motion vectors. Roughness and specular hit distance are optional but improve reflections.
A title that already feeds DLSS Ray Reconstruction has all of it, in the conventions the SDK uses by default.

**Your device:**

| API | Requirement |
|---|---|
| Direct3D 12 | Shader Model 6.6 with 32-lane waves, and a direct (graphics) command list |
| Vulkan | 1.3, plus what `mldnVkGetDeviceRequirements` returns ([section 8](#8-vulkan)) |

This release has been tested on an AMD Radeon RX 7900 GRE and an NVIDIA GeForce RTX 3050.

**Files:**

| File | Purpose |
|---|---|
| `include/nr_mldn.h` | The core API; includes the generated `nr_mldn_contract.h` |
| `include/nr_mldn_d3d12.h`, `include/nr_mldn_vulkan.h` | The structs for your graphics API |
| `include/nr_mldn_loader.h` | Header-only run-time loader |
| `nr_mldn.dll` | The runtime. Shaders and models are embedded; there are no other data files |
| `nr_mldn.lib` | Import library, only if you link instead of loading at run time |

To upscale with FSR, also ship AMD's FidelityFX DLLs **in the same folder as your executable**:

| API | DLLs |
|---|---|
| Direct3D 12 | `amd_fidelityfx_loader_dx12.dll` and `amd_fidelityfx_upscaler_dx12.dll` |
| Vulkan | `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll`, or `amd_fidelityfx_vk.dll` for FSR 3.1 alone |

## 2. Load the DLL

`mldnLoaderOpen` loads the DLL, resolves every entry point and checks that the DLL serves your headers' contract version.
Pass `nullptr` to find the DLL on the default search path. Include the loader before the other SDK headers.

```cpp
#include <cstdio>
#include <cstring>
#include <vector>

#include "nr_mldn_loader.h"
#include "nr_mldn_d3d12.h"

// Every SDK struct starts with its type and size; everything else defaults to zero.
template <class T> T MldnStruct(MlDnStructureType type)
{
    T s {};
    s.sType = type;
    s.size = sizeof(T);
    return s;
}

static MlDnLoader g_mldn;
static MlDnInstance g_instance = nullptr;
static MlDnContext g_context = nullptr;

static void MLDN_CALL OnMldnLog(void*, uint32_t level, const char* message)
{
    static const char* const names[] = { "error", "warning", "info", "debug" };
    printf("[mldn %s] %s\n", level < 4 ? names[level] : "?", message);
}

bool MldnInit(const wchar_t* dllPath)
{
    if (mldnLoaderOpen(&g_mldn, dllPath) != MLDN_SUCCESS)
        return false;   // no DLL, or it doesn't serve this contract: fall back to your own denoiser

    auto info = MldnStruct<MlDnInstanceCreateInfo>(MLDN_STYPE_INSTANCE_CREATE_INFO);
    info.contractVersion = MLDN_CONTRACT_VERSION;
    info.appName = "MyGame";
    info.logCallback = OnMldnLog;
    if (g_mldn.CreateInstance(&info, &g_instance) < MLDN_SUCCESS)
    {
        printf("mldnCreateInstance: %s\n", g_mldn.GetLastError());
        return false;
    }
    return true;
}
```

If you prefer to link `nr_mldn.lib`, leave out the loader header and call `mldnCreateInstance`, `mldnDispatch` and so on
directly. In C, the `MLDN_INIT(type, sType, variable)` macro replaces the template.

**Results:** negative values are errors, and the call did nothing useful. Positive values are warnings, and the call went
through. Always test with `result < MLDN_SUCCESS`.

## 3. Create a context

A context holds one view's history, so create one per view (split screen, each eye in VR). Creation selects a model,
declares which inputs you will send, states your conventions and picks an upscaler.

```cpp
bool MldnCreate(ID3D12Device* device, MlDnExtent2D maxRender, MlDnExtent2D display)
{
    auto dev = MldnStruct<MlDnD3D12Device>(MLDN_STYPE_D3D12_DEVICE);
    dev.device = device;

    // All zero = the conventions of a DLSS Ray Reconstruction title. Spelled out here; change what differs.
    auto conv = MldnStruct<MlDnConventions>(MLDN_STYPE_CONVENTIONS);
    conv.motionUnits = MLDN_MOTION_UNITS_PIXELS;
    conv.motionDirection = MLDN_MOTION_CURRENT_TO_PREVIOUS;
    conv.depthType = MLDN_DEPTH_HARDWARE;
    conv.depthDirection = MLDN_DEPTH_DIRECTION_REVERSED;
    conv.roughnessSource = MLDN_ROUGHNESS_SOURCE_TEXTURE;
    conv.matrixLayout = MLDN_MATRIX_ROW_MAJOR;

    const MlDnInputId ids[] = { MLDN_INPUT_COLOR,     MLDN_INPUT_DIFFUSE_ALBEDO, MLDN_INPUT_SPECULAR_ALBEDO,
                                MLDN_INPUT_NORMALS,   MLDN_INPUT_DEPTH,          MLDN_INPUT_MOTION,
                                MLDN_INPUT_ROUGHNESS, MLDN_INPUT_SPECULAR_HIT_DISTANCE };
    std::vector<MlDnInputDesc> inputs;
    for (MlDnInputId id : ids)
    {
        auto desc = MldnStruct<MlDnInputDesc>(MLDN_STYPE_INPUT_DESC);
        desc.input = id;
        inputs.push_back(desc);
    }

    auto info = MldnStruct<MlDnContextCreateInfo>(MLDN_STYPE_CONTEXT_CREATE_INFO);
    info.pNext = &conv;
    info.device = &dev;
    info.model = { 0, MLDN_MODEL_AUTO_PREFER_QUALITY };
    info.maxRenderSize = maxRender;
    info.maxDisplaySize = display;
    info.upscalerHint = MLDN_UPSCALER_AUTO;
    info.inputCount = uint32_t(inputs.size());
    info.inputs = inputs.data();

    auto chosen = MldnStruct<MlDnNegotiation>(MLDN_STYPE_NEGOTIATION);
    if (g_mldn.CreateContext(g_instance, &info, &g_context, &chosen) < MLDN_SUCCESS)
    {
        printf("mldnCreateContext: %s\n", g_mldn.GetLastError());
        return false;
    }
    printf("MLDN %u.%u.%u, upscaler %s\n", MLDN_VERSION_MAJOR(chosen.model.version),
           MLDN_VERSION_MINOR(chosen.model.version), MLDN_VERSION_PATCH(chosen.model.version), chosen.upscalerName);
    return true;
}
```

**Models.** Set `info.model` to one of these:

| Selector | Runs |
|---|---|
| `{ 0, MLDN_MODEL_AUTO_PREFER_QUALITY }` | MLDN v10 in this release: the best image |
| `{ 0, MLDN_MODEL_AUTO_PREFER_PERFORMANCE }` | MLDN v7.5 in this release: faster |
| `{ 0, MLDN_MODEL_AUTO_DEFAULT }` | The newest model (v10 in this release) |
| `{ 10, 0 }` | The newest version of family 10 |
| `{ 7, MLDN_MAKE_VERSION(7, 5, 0) }` | Exactly that version |

The automatic choices follow newer models when you update the DLL. Name an exact version if you need the image to stay
the same. `mldnEnumerateModels` lists what the DLL contains.

**Inputs.** Declare only what you will really send. A missing required input fails creation, and the error names it.
`chosen.inputs` holds a status for every input the SDK knows.

**Timing.** The first run on a machine compiles many compute pipelines, some at creation and some at the first dispatch,
and can take over ten seconds. The driver caches them afterwards. Create the context and dispatch once behind a loading
screen.

**Lifetime.** The SDK does not take a reference on your device. Keep the device alive until the context is destroyed.

## 4. Dispatch each frame

Dispatch after lighting and before tone mapping, film grain and UI.

```cpp
struct MldnTexture
{
    MlDnInputId id;
    ID3D12Resource* resource;
    D3D12_RESOURCE_STATES state;   // the state it is in now
};

struct MldnCamera
{
    float worldToView[16];
    float viewToClip[16];          // without jitter
    float jitterX, jitterY;        // render pixels
    bool cut;                      // camera cut, teleport or level load
};

bool MldnDenoise(ID3D12GraphicsCommandList* list, const std::vector<MldnTexture>& textures, const MldnCamera& camera,
                 MlDnExtent2D render, MlDnExtent2D display, float frameTimeMs, float preExposure,
                 ID3D12Resource* output, D3D12_RESOURCE_STATES outputState)
{
    std::vector<MlDnD3D12Resource> resources(textures.size());
    std::vector<MlDnFrameInput> inputs(textures.size());
    for (size_t i = 0; i < textures.size(); ++i)
    {
        resources[i] = MldnStruct<MlDnD3D12Resource>(MLDN_STYPE_D3D12_RESOURCE);
        resources[i].resource = textures[i].resource;
        resources[i].state = textures[i].state;
        inputs[i] = MldnStruct<MlDnFrameInput>(MLDN_STYPE_FRAME_INPUT);
        inputs[i].input = textures[i].id;
        inputs[i].resource = &resources[i];
    }

    auto cmd = MldnStruct<MlDnD3D12CommandList>(MLDN_STYPE_D3D12_COMMAND_LIST);
    cmd.commandList = list;
    auto out = MldnStruct<MlDnD3D12Resource>(MLDN_STYPE_D3D12_RESOURCE);
    out.resource = output;
    out.state = outputState;

    static uint32_t frameIndex = 0;
    auto frame = MldnStruct<MlDnFrameDesc>(MLDN_STYPE_FRAME_DESC);
    frame.commandList = &cmd;
    frame.renderSize = render;
    frame.displaySize = display;
    frame.flags = MLDN_FRAME_FLAG_HAS_WORLD_TO_VIEW | MLDN_FRAME_FLAG_HAS_VIEW_TO_CLIP;
    if (camera.cut)
        frame.flags |= MLDN_FRAME_FLAG_RESET;
    frame.frameIndex = frameIndex++;
    frame.frameTimeDeltaMs = frameTimeMs;
    frame.jitterX = camera.jitterX;
    frame.jitterY = camera.jitterY;
    frame.motionVectorScaleX = 1.0f;
    frame.motionVectorScaleY = 1.0f;
    frame.preExposure = preExposure;   // 1 if you don't pre-expose
    memcpy(frame.worldToView, camera.worldToView, sizeof(frame.worldToView));
    memcpy(frame.viewToClip, camera.viewToClip, sizeof(frame.viewToClip));
    frame.inputCount = uint32_t(inputs.size());
    frame.inputs = inputs.data();
    frame.output = &out;

    auto result = MldnStruct<MlDnDispatchResult>(MLDN_STYPE_DISPATCH_RESULT);
    if (g_mldn.Dispatch(g_context, &frame, &result) < MLDN_SUCCESS)
    {
        printf("mldnDispatch: %s\n", g_mldn.GetLastError());
        return false;
    }
    // With the automatic upscaler: the render-size image means that no upscaler was found
    return result.outputSize.width == display.width && result.outputSize.height == display.height;
}
```

**After the call**, set your descriptor heaps, compute root signature and pipeline state again; the SDK and FSR replace
them. Your resources are back in the states you passed.

**Resource states (Direct3D 12).** Pass the state each texture is really in. With FSR, depth, motion and the exposure
texture must be in a shader-resource state (`NON_PIXEL_SHADER_RESOURCE`, optionally with `PIXEL_SHADER_RESOURCE`), so
transition depth out of `DEPTH_WRITE` first.

**Subrects.** If the render rectangle sits inside a bigger texture, put its top-left corner in `MlDnFrameInput.x` and
`.y`. With FSR, depth and motion must start at (0, 0).

**Output.** The SDK copies its RGBA16F result into the top-left of `frame.output`. That texture must be in the
`R16G16B16A16` format family and large enough for the result. If yours has another format, leave `frame.output` null and
read `result.output` instead: it points to an `MlDnD3D12Resource` that names the SDK's texture and its state. It is valid
until the next dispatch, and must be returned to that state.

**Pre-exposure.** Send the colour already multiplied by `preExposure`; the output is multiplied by the same value.

**Frames in flight.** Keep at most 8 dispatches of a context in flight. Resources the SDK replaces are freed after 8
further dispatches.

**Threads.** Don't call into the same context from two threads at once. The log callback runs on the calling thread.

## 5. Choose who upscales

Set `upscalerHint` at creation, or the `sdk.upscaler.hint` setting later:

| Hint | Result |
|---|---|
| `MLDN_UPSCALER_AUTO` | The newest FSR available, else no upscale |
| `MLDN_UPSCALER_FSR4` | FSR 4 where the GPU has it, else the newest FSR available |
| `MLDN_UPSCALER_FSR3` | FSR 3.1 |
| `MLDN_UPSCALER_NONE` | The denoised image at render resolution, still jittered and pre-exposed, for your own upscaler |

`MLDN_UPSCALER_MLDN_DISPLAY` needs a model with its own display stage. The models in this release have none.

If no FidelityFX DLL is found, the output is the render-size image and no error is returned. Check `result.outputSize` or
`result.upscaler`. The exact FSR version is known after the first dispatch, in `upscalerName` from `mldnGetNegotiation`.

**If your game already loads FidelityFX,** hand the SDK your entry points and it won't look for the DLLs. Fill this
struct and chain it with `conv.pNext = &ffx` before `CreateContext`:

```cpp
MlDnFfxEntryPoints MldnUseHostFfx(HMODULE ffxLoader)
{
    auto ffx = MldnStruct<MlDnFfxEntryPoints>(MLDN_STYPE_FFX_ENTRY_POINTS);
    ffx.createContext = reinterpret_cast<void*>(GetProcAddress(ffxLoader, "ffxCreateContext"));
    ffx.destroyContext = reinterpret_cast<void*>(GetProcAddress(ffxLoader, "ffxDestroyContext"));
    ffx.configure = reinterpret_cast<void*>(GetProcAddress(ffxLoader, "ffxConfigure"));
    ffx.query = reinterpret_cast<void*>(GetProcAddress(ffxLoader, "ffxQuery"));
    ffx.dispatch = reinterpret_cast<void*>(GetProcAddress(ffxLoader, "ffxDispatch"));
    return ffx;
}
```

**Exposure.** FSR uses its automatic exposure unless you set `frame.exposureTexture` to a 1x1 texture.

## 6. Change things at run time

| Change | What to do |
|---|---|
| Camera cut, teleport, level load | Set `MLDN_FRAME_FLAG_RESET` on that frame |
| Render size, up to `maxRenderSize` | Pass the new size. The SDK reallocates its buffers and drops the history |
| Render size above `maxRenderSize` | Wait for the GPU, then destroy and recreate the context |
| Display size | Pass the new size. The history restarts |
| Model | `mldnSetModel`. It works while frames are in flight, drops the history and resets the model's own settings |
| Upscaler, sharpness, model options | `mldnSetSetting`. Changing the upscaler restarts the history |

Because every change of render size reallocates and drops the history, dynamic resolution that moves every few frames
is not practical in this release. Use a few fixed steps, changed rarely.

**Settings.** Build your options menu from `mldnEnumerateSettings`, which returns a label, description, type, range and
default for each key. The keys in this release:

| Key | Models | Values | Default |
|---|---|---|---|
| `sdk.upscaler.hint` | all | an `MlDnUpscaler` value | your `upscalerHint` |
| `sdk.upscaler.sharpness` | all | 0 to 1; FSR's sharpening | 0.5 |
| `v7.detail.blend` | v7.5 | on / off; blends in the game's own colour where it helps, for sharper posters and text | on |
| `v7.shading.normal_detail` | v7.5 | on / off; restores fine normal-map shading | on |
| `v10.shading.normal_detail` | v10 | on / off; restores fine normal-map shading | on |
| `v10.perf.trim_pooling` | v10 | 0 exact, 2 or 4 pixel lattice; higher is faster | 4 |
| `v10.edges.calm` | v10 | on / off; less shimmer on wire fences and other thin shapes, slightly softer grass and carving | off |
| `v7.skin.steady`, `v10.skin.steady` | v7.5, v10 | on / off; steadies the colour of skin where `SSS_GUIDE` marks it | on |

```cpp
void MldnListSettings()
{
    uint32_t count = 0;
    g_mldn.EnumerateSettings(g_context, &count, nullptr);
    std::vector<MlDnSettingInfo> settings(count, MldnStruct<MlDnSettingInfo>(MLDN_STYPE_SETTING_INFO));
    g_mldn.EnumerateSettings(g_context, &count, settings.data());
    for (uint32_t i = 0; i < count; ++i)
        printf("%s (%s) = %g, default %g\n", settings[i].label, settings[i].key, settings[i].value,
               settings[i].defaultValue);
}

// saved: the player's values, by key. Every value is a double, on / off included.
bool MldnSwitchModel(MlDnModelSelector model, const std::vector<std::pair<const char*, double>>& saved)
{
    auto chosen = MldnStruct<MlDnNegotiation>(MLDN_STYPE_NEGOTIATION);
    if (g_mldn.SetModel(g_context, model, &chosen) < MLDN_SUCCESS)
        return false;   // the previous model keeps running
    for (const auto& [key, value] : saved)
        g_mldn.SetSetting(g_context, key, value);   // MLDN_ERROR_NOT_FOUND: the new model doesn't have this key
    return true;
}
```

`mldnSetModel` puts the model's own keys back to their defaults, so apply the player's saved values again, as above. The
`sdk.*` values carry over.

## 7. Shut down

Wait until the GPU has finished every command list that contains a dispatch, then:

```cpp
void MldnShutdown()
{
    if (g_context)
        g_mldn.DestroyContext(g_context);
    if (g_instance)
        g_mldn.DestroyInstance(g_instance);
    g_context = nullptr;
    g_instance = nullptr;
    mldnLoaderClose(&g_mldn);
}
```

## 8. Vulkan

The steps are the same, with three differences: the SDK has a say in how you create the device, images carry their
layout and synchronisation, and a command buffer replaces the command list. Include `nr_mldn_vulkan.h` in place of
`nr_mldn_d3d12.h`.

### Create the device with what the SDK needs

Load the DLL and create the MLDN instance **before** your `VkDevice`, then query the requirements:

```cpp vulkan
struct MldnVkNeeds
{
    std::vector<const char*> extensions;   // add to ppEnabledExtensionNames
    const void* features = nullptr;        // a VkPhysicalDeviceFeatures2 chain, for VkDeviceCreateInfo::pNext
};

bool MldnVkQueryNeeds(VkPhysicalDevice physicalDevice, MldnVkNeeds& needs)
{
    const auto getRequirements = reinterpret_cast<PFN_mldnVkGetDeviceRequirements>(g_mldn.VkGetDeviceRequirements);
    auto req = MldnStruct<MlDnVkDeviceRequirements>(MLDN_STYPE_VK_DEVICE_REQUIREMENTS);
    if (!getRequirements || getRequirements(g_instance, physicalDevice, &req) < MLDN_SUCCESS)
        return false;

    needs.extensions.assign(req.requiredExtensions, req.requiredExtensions + req.requiredExtensionCount);
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, available.data());
    for (uint32_t i = 0; i < req.optionalExtensionCount; ++i)
        for (const VkExtensionProperties& e : available)
            if (!strcmp(e.extensionName, req.optionalExtensions[i]))
                needs.extensions.push_back(req.optionalExtensions[i]);

    needs.features = req.requiredFeatures;   // instance-owned, valid until the next query
    return true;
}
```

Create the `VkInstance` and the device for Vulkan 1.3. If you have a feature chain of your own, merge the two: set each
feature that is `VK_TRUE` in the SDK's chain in yours. Vulkan does not allow the same struct twice in a chain, nor
`VkPhysicalDeviceVulkan12Features` / `13Features` next to the individual structs they replace.

### Create the context

Use the function from [section 3](#3-create-a-context) with this struct as `info.device`:

```cpp vulkan
MlDnVkDevice MldnVkDevice(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, uint32_t queueFamily,
                          const std::vector<const char*>& enabledExtensions, const void* enabledFeatures)
{
    auto dev = MldnStruct<MlDnVkDevice>(MLDN_STYPE_VK_DEVICE);
    dev.instance = instance;
    dev.physicalDevice = physicalDevice;
    dev.device = device;
    dev.queueFamilyIndex = queueFamily;   // of the command buffers you dispatch into
    dev.apiVersion = VK_API_VERSION_1_3;
    dev.getInstanceProcAddr = vkGetInstanceProcAddr;
    dev.enabledExtensionCount = uint32_t(enabledExtensions.size());
    dev.enabledExtensions = enabledExtensions.data();
    dev.enabledFeatures = enabledFeatures;
    return dev;
}
```

`enabledExtensions` and `enabledFeatures` are what you really created the device with. The SDK uses them to decide
whether it can run its fast matrix (`VK_KHR_cooperative_matrix`) path; left empty, it runs slower.

### Describe the images

```cpp vulkan
MlDnVkImage MldnVkImage(VkImage image, VkFormat format, VkImageAspectFlags aspect, VkImageLayout layout,
                        VkPipelineStageFlags2 lastStages, VkAccessFlags2 lastAccess, uint32_t queueFamily,
                        VkExtent2D extent)
{
    auto img = MldnStruct<MlDnVkImage>(MLDN_STYPE_VK_IMAGE);
    img.image = image;
    img.format = format;
    img.subresourceRange = { aspect, 0, 1, 0, 1 };
    img.layout = layout;             // current layout, restored after the dispatch
    img.stageMask = lastStages;      // the last stages that touched it; the SDK waits for them
    img.accessMask = lastAccess;
    img.queueFamilyIndex = queueFamily;
    img.extent = extent;
    return img;
}
```

Point `MlDnFrameInput.resource` and `frame.output` at these, and `frame.commandList` at an `MlDnVkCommandBuffer`. The
command buffer must be recording and outside a render pass.

| Image | Usage flags it needs |
|---|---|
| Every input | `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` |
| Depth, motion and exposure, with FSR | also `VK_IMAGE_USAGE_SAMPLED_BIT`; mip 0 and layer 0 |
| Output | `VK_IMAGE_USAGE_TRANSFER_DST_BIT`; 8-byte texels, such as `VK_FORMAT_R16G16B16A16_SFLOAT` |

After the call, bind your pipelines and descriptor sets again.

## Reference: inputs

All inputs are single-sampled 2D textures at render resolution.

| Input | Needed | Content |
|---|---|---|
| `COLOR` | required | The noisy ray-traced frame: direct and indirect, diffuse and specular, emission included. Linear HDR, pre-exposed |
| `DIFFUSE_ALBEDO` | required | Diffuse reflectance of the primary surface, linear, 0 to 1 |
| `SPECULAR_ALBEDO` | required | Pre-integrated specular reflectance (the environment BRDF term), linear. Not F0 |
| `NORMALS` | required | World-space shading normal |
| `DEPTH` | required | Depth of the primary surface |
| `MOTION` | required | Screen motion of the primary surface. No jitter in it |
| `ROUGHNESS` | optional | Perceptual roughness in `.x`, or in `.w` of the normals |
| `SPECULAR_HIT_DISTANCE` | optional | World distance from the surface to the reflection ray's hit. 0 = no ray, 65504 or more = miss. Without it, reflections are not reprojected |
| `COLOR_BIAS_MASK` | optional, v7.5 | 0 to 1 in `.x`: where `COLOR` is already noise-free and should be kept (screens, holograms, particles) |
| `TRANSPARENCY_LAYER` | optional | A noise-free layer to composite after denoising; see below |
| `COLOR_BEFORE_TRANSPARENCY` | optional | `COLOR` as it was before the transparent passes; see below |
| `SSS_GUIDE` | optional | What the subsurface-scattering pass added to the lighting, signed, in `.x`; see below |

**Without a roughness texture,** a four-channel normal texture's `.w` is read as roughness. If that channel holds
something else, send a roughness texture.

**Transparency.** Particles, fog and transparent surfaces drawn after the lighting are noise-free and should not be
denoised. There are two ways to keep them out; send one of them, or none if `COLOR` holds no such passes.

- `TRANSPARENCY_LAYER`: the transparent passes on their own, not in `COLOR`. Premultiplied RGBA, linear HDR, pre-exposed
  like the colour: `rgb` is the layer times its opacity and `a` is the opacity. The model denoises `COLOR` and composites
  `denoised * (1 - a) + rgb` before upscaling. This is the cheaper form; DLSS-RR's single-texture transparency layer maps
  to it as is.
- `COLOR_BEFORE_TRANSPARENCY`: a copy of `COLOR` taken before the transparent passes, same format and exposure, while
  `COLOR` has them blended in. The model denoises the copy and puts back what the transparent passes changed, with their
  opacity estimated per pixel from the two, so the copy's noise does not show through blended surfaces. Pixels the copy
  leaves at 0 (drawn only by the transparent passes, a sky for instance) take `COLOR` as is. Use it when your renderer
  cannot keep the transparent passes apart; it costs a little more.

If both are sent, `TRANSPARENCY_LAYER` is used.

**Skin.** Denoised skin can flicker in colour, because its light arrives in few, scattered samples. With `SSS_GUIDE`, the
screen-space subsurface-scattering guide (DLSS-RR's `ScreenSpaceSubsurfaceScatteringGuide` maps to it as is), the SDK
finds the pixels where subsurface scattering is a noticeable share of the colour and steadies their colour over time
along the motion; their brightness stays as denoised. The `v7.skin.steady` / `v10.skin.steady` settings turn it off.
Without the guide nothing changes.

**Accepted but unused in this release:** `MATERIAL_FLAGS`, `MATERIAL_ID`, `SPECULAR_MOTION`, `DISOCCLUSION`,
`DIFFUSE_HIT_DISTANCE`, `REFLECTED_ALBEDO`, `TRANSPARENCY_HINT`, `TRANSPARENCY_COMPOSITION_MASK`, `SHADOW_HINT`,
`REFLECTION_HINT` and `RESPONSIVITY_MASK`. They are reserved for later models, so there is no benefit in sending them yet.

### Formats

| Channels | Direct3D 12 (`DXGI_FORMAT_`) | Vulkan (`VK_FORMAT_`) |
|---|---|---|
| 4 | `R32G32B32A32_FLOAT`, `R16G16B16A16_FLOAT` / `UNORM` / `SNORM`, `R10G10B10A2_UNORM`, `R8G8B8A8_UNORM` / `SNORM`, `B8G8R8A8_UNORM` | The same, with `A2B10G10R10_UNORM_PACK32` for 10:10:10:2 |
| 3 | `R32G32B32_FLOAT`, `R11G11B10_FLOAT`, `R9G9B9E5_SHAREDEXP` | `R32G32B32_SFLOAT`, `B10G11R11_UFLOAT_PACK32`, `E5B9G9R9_UFLOAT_PACK32` |
| 2 | `R32G32_FLOAT`, `R16G16_FLOAT` / `UNORM` / `SNORM`, `R8G8_UNORM` | The same |
| 1 | `R32_FLOAT`, `R16_FLOAT` / `UNORM`, `R8_UNORM` | The same |
| Depth | `D32_FLOAT`, `D32_FLOAT_S8X24_UINT`, `D24_UNORM_S8_UINT`, `D16_UNORM` | `D32_SFLOAT`, `D32_SFLOAT_S8_UINT`, `D24_UNORM_S8_UINT`, `X8_D24_UNORM_PACK32`, `D16_UNORM` |

- Typeless Direct3D 12 textures are read as the float format of their layout where there is one, else as UNORM.
- **sRGB formats are read without the sRGB conversion.** Store albedo linearly.
- A required input in another format fails the dispatch. An optional one is silently treated as absent.

## Reference: conventions

State these in `MlDnConventions`. The first value listed is the default.

| Field | Values |
|---|---|
| `motionUnits` | `PIXELS` (render pixels), `UV` (fractions of the render size) |
| `motionDirection` | `CURRENT_TO_PREVIOUS`, `PREVIOUS_TO_CURRENT` |
| `depthType` | `HARDWARE`, `LINEAR_VIEW_Z` |
| `depthDirection` | `REVERSED` (1 at the near plane), `STANDARD` (0 at the near plane) |
| `roughnessSource` | `TEXTURE`, `NORMALS_W` |
| `matrixLayout` | `ROW_MAJOR`, `COLUMN_MAJOR` |

### Jitter

`jitterX` and `jitterY` are in render pixels, x to the right and y down. The sample stored in render pixel `i` was taken
at `i + 0.5 - jitter`:

```text
   pixel i                               pixel i + 1
   |---------+---------|---------------------|
   i     i + 0.3   i + 0.5
             ^
             the sample's position with jitterX = 0.2
```

This is the convention of DLSS and FSR. To apply it, offset the projected position by `+2 * jitterX / renderWidth` in
NDC x and `-2 * jitterY / renderHeight` in NDC y. Use a sequence that averages to zero, such as Halton (2, 3) minus 0.5.
The matrices you send must not contain the jitter.

### Motion

After `motionVectorScale` and the units are applied, `current position + motion = previous position`, in render pixels.

```text
   previous frame: the surface is at x = 96.5
   current frame:  the surface is at x = 100.0      ->  motion.x = -3.5
```

Use `motionVectorScale` to convert other encodings. For example, for motion in NDC with y up, keep `PIXELS` and set the
scale to `(renderWidth / 2, -renderHeight / 2)`. A scale of 0 counts as 1.

### Depth

- Hardware depth must come from a perspective projection with a 0 to 1 depth range. Reversed, standard, finite and
  infinite far planes all work.
- Leave pixels with nothing drawn at the exact clear value: 0 for reversed depth, 1 for standard. The SDK treats them as
  sky and ignores their G-buffer. Linear depth has no such test.
- With FSR, use hardware depth. FSR reads your depth texture directly.

### Matrices

Send `worldToView` and an unjittered `viewToClip` every frame, with both `HAS` flags. Without `viewToClip`, hardware depth
can't be made linear. Without `worldToView`, normals stay in world space.

To find your layout, look at where the translation sits in the sixteen floats of `worldToView`:

| Translation at elements | Layout |
|---|---|
| 12, 13, 14 | `MLDN_MATRIX_ROW_MAJOR`: DirectXMath, and GLM as it lies in memory |
| 3, 7, 11 | `MLDN_MATRIX_COLUMN_MAJOR` |

Left-handed and right-handed views both work. `viewToClip` must describe Direct3D clip space, with y up. If your Vulkan
projection flips y inside the matrix, undo that flip in the copy you send.

### Normals, roughness and units

- Normals are in world space. UNORM formats are decoded as `x * 2 - 1`; float and SNORM formats are used as they are.
- Roughness is perceptual (the authored value), not squared.
- World units are up to you, but hit distances and the matrices must use the same ones.

## Reference: errors, memory and profiling

`mldnGetLastError` returns the calling thread's last message. The same details go to the log callback.

| Result | Usual reason |
|---|---|
| `MLDN_ERROR_INCOMPATIBLE_VERSION` | The DLL doesn't serve your headers' contract version |
| `MLDN_ERROR_MISSING_INPUT` | A required input wasn't declared at creation |
| `MLDN_ERROR_UNSUPPORTED` | A convention or view format this release doesn't implement |
| `MLDN_ERROR_INVALID_ARGUMENT` | A wrong `sType`, a render size above the maximum, or no display size with an upscaler |
| `MLDN_ERROR_DEVICE` | Pipeline creation or allocation failed, or a required input is missing from the frame |
| `MLDN_ERROR_UPSCALER` | FidelityFX failed. The DLLs are often missing from the executable's folder |
| `MLDN_WARN_FALLBACK` | The requested upscaler isn't available. The negotiation says what replaced it |
| `MLDN_WARN_IGNORED` | A struct in a `pNext` chain was skipped |

**Memory.** `mldnGetMemoryUsage` reports the GPU memory a context holds, without FSR's own. Measured in this release on
Direct3D 12:

| Render size | v10, RX 7900 GRE | v7.5, RX 7900 GRE | v10, RTX 3050 | v7.5, RTX 3050 |
|---|---|---|---|---|
| 1280x720 | 690 MiB | 690 MiB | 1260 MiB | 1190 MiB |
| 1524x857 | 930 MiB | 980 MiB | 1790 MiB | 1680 MiB |
| 1920x1080 | 1530 MiB | 1540 MiB | 2830 MiB | 2660 MiB |
| 2560x1440 | 2600 MiB | 2730 MiB | not measured | not measured |

These are with FSR at twice the render size. The output size hardly matters: about 10 MiB between 2560x1440 and
3048x1714.

A model switch holds both models' memory until the old one is freed, 8 dispatches later.

**GPU timings.** Chain an `MlDnD3D12Profiler` (a timestamp query heap) or `MlDnVkProfiler` (a timestamp query pool, reset
before the dispatch) on `MlDnFrameDesc.pNext`; 512 queries are plenty. `mldnGetProfileStages` then names the stages:
stage `i` lies between timestamps `i` and `i + 1`. [profile.h](../samples/minimal/profile.h) shows
how to turn them into milliseconds.

## Checklist

- [ ] The FidelityFX DLLs are next to the executable, or you pass your own entry points.
- [ ] Context creation and a first dispatch run behind a loading screen.
- [ ] The log shows the model and upscaler you expect, and `result.outputSize` is the display size.
- [ ] Albedo is linear, and specular albedo is the pre-integrated term.
- [ ] Sky pixels keep the exact depth clear value.
- [ ] Motion vectors and matrices contain no jitter.
- [ ] A static scene with a still camera converges and stays still.
- [ ] A panning camera leaves no trails. If it does, check the motion's sign and scale.
- [ ] The reset flag is set on camera cuts.
- [ ] Descriptor heaps, root signature and pipeline are set again after the dispatch.
- [ ] The Direct3D 12 debug layer or the Vulkan validation layer reports no errors, apart from the two known ones below.
- [ ] The game still runs, with its own denoiser, when `nr_mldn.dll` is missing.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| `FidelityFX: no upscaler versions` | The loader DLL was found but the upscaler DLL wasn't. Put both next to the executable |
| The image fills only the top-left of the output | No upscaler ran; the output is at render resolution |
| Ghosting or smearing in motion | Motion has the wrong sign, scale or direction, or contains jitter |
| The whole image shakes or stays blurry when still | The jitter's sign or units are wrong, or it is baked into `viewToClip` |
| Reflections smear, or detail on surfaces looks wrong | Matrix layout, clip-space y, or normals that aren't in world space |
| Surfaces look washed out or too dark | sRGB-encoded albedo, or F0 sent as specular albedo |
| Halos or noise around the sky | Sky depth isn't exactly the clear value |
| Everything has the same gloss, or metals look rough | Roughness is squared, or read from an unrelated `normals.w` |
| Device removed at the first frame | A compute command list, or a wrong resource state. Turn on the debug layer |
| A long stall at the first frame | First-run pipeline compilation; move it behind a loading screen |

**Two messages you can ignore:**

- Direct3D 12, on GPUs without 64-lane waves (NVIDIA among them): `Shader wants wave lane count of 64` while the context
  is created. The SDK then uses its 32-lane variants. Mute message 622 if your build breaks on errors.
- Vulkan, with FSR 4: `VUID-vkCmdDispatch-OpImageWrite-08795` on images such as `rw_history_color` and `rw_rcas_output`.
  They come from FSR 4's own shaders.

## Limits of this release

- These conventions are defined in the headers but rejected with `MLDN_ERROR_UNSUPPORTED`: view-space normals, octahedral
  normals, alpha (squared) roughness and sqrt-encoded albedo.
- `MlDnD3D12Resource.viewFormat` must be `DXGI_FORMAT_UNKNOWN` or the resource's own format.
- `MlDnConventions.unitsToMeters`, `MlDnFrameDesc.exposure` and `MlDnInputDesc.format` are not read. Use `exposureTexture`
  for exposure.
- MLDN v10 does not use `COLOR_BIAS_MASK`, although the negotiation lists it as consumed.
- `mldnEnumerateModels` does not test the device. If a GPU can't run a model, `mldnCreateContext` fails, so handle that
  error with a fallback.
- Compute queues are not supported on Direct3D 12.

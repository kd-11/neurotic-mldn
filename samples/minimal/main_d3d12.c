/* MLDN minimal sample, D3D12 (C99): runs the demo scene through nr_mldn.dll the way a game integrates it.

       sample_d3d12 [--scene mirror_semigloss.mldnscene] [--out dir] [--upscaler none|display|fsr|fsr4] [--adapter N]
                    [--raw file] [--set key=value] [--scale 1|2] [--profile]
                    [--model default|perf|quality|F|M.m.p] [--repeat N] [--switch-model SPEC --switch-at N]

   Per frame: the scene's inputs are uploaded into game-like textures (their own formats, in a shader-readable
   state), mldnDispatch records the denoiser into the frame's command list, and the output texture is read back.
   With --upscaler none (render resolution) every frame is scored against the scene's converged reference; the noisy
   input's score is the baseline. Writes PNGs of frames 0, 7 and the last (and input | output | reference for the
   last at render resolution). --raw: every frame's output as float RGB, for comparing two runs (sample_vulkan
   --compare). --set: an SDK setting before the first frame (repeatable). fsr: FSR 3.1; fsr4: FSR 4 where the GPU has
   it, the newest FSR otherwise (the FidelityFX loader, amd_fidelityfx_loader_dx12.dll and
   amd_fidelityfx_upscaler_dx12.dll next to the sample or nr_mldn.dll). --scale:
   the display size for the display stage and FSR (default twice the render size; 1 = native). --profile: per-stage
   GPU times (MlDnD3D12Profiler, mldnGetProfileStages; profile.h). Scenes without a reference plane are not scored.
   --repeat: every frame dispatched N times back to back (only the last profiled): the GPU stays busy as in a game, so
   the times are not those of an idle GPU waking up; the history advances N times a frame (compare runs of the same N).
   --switch-model: mldnSetModel to another model before frame --switch-at (default the middle frame), as a menu does
   while the game runs. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nr_mldn.h"
#include "nr_mldn_d3d12.h"

#include "image_out.h"
#include "profile.h"
#include "model_arg.h"
#include "scene.h"

#define CHECK(hr, what)                                          \
    do                                                           \
    {                                                            \
        if (FAILED(hr))                                          \
        {                                                        \
            printf("%s failed: 0x%08lx\n", what, (unsigned long)(hr)); \
            return 1;                                            \
        }                                                        \
    } while (0)

static void MLDN_CALL on_log(void* user, uint32_t level, const char* message)
{
    static const char* names[] = { "error", "warning", "info", "debug" };
    (void)user;
    printf("  [mldn %s] %s\n", level < 4 ? names[level] : "?", message);
}

/* The adapter: index `force` if >= 0, else the first NVIDIA one, else the first hardware one. */
static ID3D12Device* create_device(int force)
{
    IDXGIFactory1* factory = NULL;
    IDXGIAdapter1* adapter = NULL;
    IDXGIAdapter1* pick = NULL;
    ID3D12Device* device = NULL;
    UINT i;
    if (FAILED(CreateDXGIFactory1(&IID_IDXGIFactory1, (void**)&factory)))
        return NULL;
    for (i = 0; IDXGIFactory1_EnumAdapters1(factory, i, &adapter) == S_OK; ++i)
    {
        DXGI_ADAPTER_DESC1 d;
        IDXGIAdapter1_GetDesc1(adapter, &d);
        if (!(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
            ((force >= 0 && (UINT)force == i) || (force < 0 && (d.VendorId == 0x10DE || !pick))))
        {
            if (pick)
                IDXGIAdapter1_Release(pick);
            pick = adapter;
            continue;
        }
        IDXGIAdapter1_Release(adapter);
    }
    if (pick)
    {
        DXGI_ADAPTER_DESC1 d;
        IDXGIAdapter1_GetDesc1(pick, &d);
        printf("adapter: %ls\n", d.Description);
        D3D12CreateDevice((IUnknown*)pick, D3D_FEATURE_LEVEL_12_0, &IID_ID3D12Device, (void**)&device);
        IDXGIAdapter1_Release(pick);
    }
    IDXGIFactory1_Release(factory);
    return device;
}

static ID3D12Resource* create_texture(ID3D12Device* device, uint32_t width, uint32_t height, DXGI_FORMAT format,
                                      D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES heap;
    D3D12_RESOURCE_DESC desc;
    ID3D12Resource* r = NULL;
    memset(&heap, 0, sizeof(heap));
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = width;
    desc.Height = height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = format;
    desc.SampleDesc.Count = 1;
    desc.Flags = flags;
    if (FAILED(ID3D12Device_CreateCommittedResource(device, &heap, D3D12_HEAP_FLAG_NONE, &desc, state, NULL,
                                                    &IID_ID3D12Resource, (void**)&r)))
        return NULL;
    return r;
}

static ID3D12Resource* create_buffer(ID3D12Device* device, UINT64 bytes, D3D12_HEAP_TYPE type,
                                     D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES heap;
    D3D12_RESOURCE_DESC desc;
    ID3D12Resource* r = NULL;
    memset(&heap, 0, sizeof(heap));
    heap.Type = type;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(ID3D12Device_CreateCommittedResource(device, &heap, D3D12_HEAP_FLAG_NONE, &desc, state, NULL,
                                                    &IID_ID3D12Resource, (void**)&r)))
        return NULL;
    return r;
}

static D3D12_RESOURCE_BARRIER transition(ID3D12Resource* r, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER b;
    memset(&b, 0, sizeof(b));
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = before;
    b.Transition.StateAfter = after;
    return b;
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
    const char* sets[16];
    int setCount = 0, adapter = -1, display = 0, fsr = 0, profile = 0, repeat = 1, rep, refPlane, i;
    int switchModel = 0, switchAt = -1;
    MlDnModelSelector switchSel = { 0, 0 };
    uint32_t scale = 2;
    ID3D12QueryHeap* queries = NULL;
    ID3D12Resource* queryReadback = NULL;
    double ticksPerMs = 1.0;
    static Profile prof;
    Scene scene;
    ID3D12Device* device;
    ID3D12CommandQueue* queue = NULL;
    ID3D12CommandAllocator* allocator = NULL;
    ID3D12GraphicsCommandList* list = NULL;
    ID3D12Fence* fence = NULL;
    HANDLE event;
    UINT64 fenceValue = 0;
    ID3D12Resource* textures[SCENE_MAX_PLANES] = { 0 };
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprints[SCENE_MAX_PLANES];
    UINT rows[SCENE_MAX_PLANES];
    UINT64 uploadBytes = 0;
    ID3D12Resource *upload, *output, *readback;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT outFootprint;
    uint8_t* uploadPtr = NULL;
    uint32_t inputCount = 0, outW, outH, t, k;
    int inputPlane[SCENE_MAX_PLANES];
    MlDnInstance instance = NULL;
    MlDnContext context = NULL;
    MlDnModelSelector modelSel = { 0u, MLDN_MODEL_AUTO_DEFAULT };
    MlDnResult r;
    float *outRgb, *refRgb, *inRgb;
    double sumOut = 0.0, sumIn = 0.0;
    FILE* raw = NULL;
    D3D12_COMMAND_QUEUE_DESC qd;

    for (i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--scene") && i + 1 < argc)
            scenePath = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc)
            outDir = argv[++i];
        else if (!strcmp(argv[i], "--raw") && i + 1 < argc)
            rawPath = argv[++i];
        else if (!strcmp(argv[i], "--set") && i + 1 < argc && setCount < 16)
            sets[setCount++] = argv[++i];
        else if (!strcmp(argv[i], "--adapter") && i + 1 < argc)
            adapter = atoi(argv[++i]);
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
        else if (!strcmp(argv[i], "--upscaler") && i + 1 < argc)
        {
            const char* u = argv[++i];
            display = strcmp(u, "none") != 0;   /* display stage or FSR: twice the render size */
            fsr = !strcmp(u, "fsr") ? 3 : !strcmp(u, "fsr4") ? 4 : 0;
        }
    }
    if (scene_load(&scene, scenePath))
        return 1;
    printf("scene %s: %ux%u, %u frames\n", scenePath, scene.width, scene.height, scene.frameCount);
    outW = display ? scene.width * scale : scene.width;
    outH = display ? scene.height * scale : scene.height;
    refPlane = scene_plane(&scene, 0);

    /* ---- The game's device and its frame loop objects. */
    device = create_device(adapter);
    if (!device)
    {
        printf("no D3D12 device\n");
        return 1;
    }
    memset(&qd, 0, sizeof(qd));
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    CHECK(ID3D12Device_CreateCommandQueue(device, &qd, &IID_ID3D12CommandQueue, (void**)&queue), "queue");
    CHECK(ID3D12Device_CreateCommandAllocator(device, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator,
                                              (void**)&allocator), "allocator");
    CHECK(ID3D12Device_CreateCommandList(device, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, NULL,
                                         &IID_ID3D12GraphicsCommandList, (void**)&list), "command list");
    CHECK(ID3D12Device_CreateFence(device, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void**)&fence), "fence");
    if (profile)
    {
        /* --profile: the SDK writes its timestamps into this heap, resolved into a readback buffer each frame. */
        D3D12_QUERY_HEAP_DESC hd;
        UINT64 frequency = 0;
        memset(&hd, 0, sizeof(hd));
        hd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        hd.Count = PROFILE_QUERIES;
        CHECK(ID3D12Device_CreateQueryHeap(device, &hd, &IID_ID3D12QueryHeap, (void**)&queries), "query heap");
        queryReadback = create_buffer(device, (UINT64)PROFILE_QUERIES * sizeof(uint64_t), D3D12_HEAP_TYPE_READBACK,
                                      D3D12_RESOURCE_STATE_COPY_DEST);
        CHECK(ID3D12CommandQueue_GetTimestampFrequency(queue, &frequency), "timestamp frequency");
        ticksPerMs = (double)frequency / 1000.0;
    }
    event = CreateEventW(NULL, FALSE, FALSE, NULL);

    /* ---- The inputs as the game has them: one texture per input, in its own format; one upload buffer per frame. */
    for (k = 0; k < scene.planeCount; ++k)
    {
        D3D12_RESOURCE_DESC desc;
        UINT64 rowBytes, total;
        if (!scene.planes[k].inputId)
            continue;
        textures[k] = create_texture(device, scene.width, scene.height, (DXGI_FORMAT)scene.planes[k].dxgiFormat,
                                     D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
        if (!textures[k])
        {
            printf("cannot create the %s texture\n", scene.planes[k].name);
            return 1;
        }
        memset(&desc, 0, sizeof(desc));
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = scene.width;
        desc.Height = scene.height;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = (DXGI_FORMAT)scene.planes[k].dxgiFormat;
        desc.SampleDesc.Count = 1;
        uploadBytes = (uploadBytes + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1) &
                      ~(UINT64)(D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1);
        ID3D12Device_GetCopyableFootprints(device, &desc, 0, 1, uploadBytes, &footprints[k], &rows[k], &rowBytes,
                                           &total);
        uploadBytes += total;
        inputPlane[inputCount++] = (int)k;
    }
    upload = create_buffer(device, uploadBytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
    if (!upload)
        return 1;
    CHECK(ID3D12Resource_Map(upload, 0, NULL, (void**)&uploadPtr), "map upload");

    /* The game's output texture (UAV-capable, RGBA16F) and a readback buffer for the sample's checks. */
    output = create_texture(device, outW, outH, DXGI_FORMAT_R16G16B16A16_FLOAT,
                            D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON);
    {
        D3D12_RESOURCE_DESC desc;
        UINT outRows;
        UINT64 rowBytes, total;
        memset(&desc, 0, sizeof(desc));
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = outW;
        desc.Height = outH;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        desc.SampleDesc.Count = 1;
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        ID3D12Device_GetCopyableFootprints(device, &desc, 0, 1, 0, &outFootprint, &outRows, &rowBytes, &total);
        readback = create_buffer(device, total, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
    }
    if (!output || !readback)
        return 1;

    /* ---- MLDN: instance, the default model, a context for this device and these inputs. */
    {
        MLDN_INIT(MlDnInstanceCreateInfo, MLDN_STYPE_INSTANCE_CREATE_INFO, ici);
        MLDN_INIT(MlDnD3D12Device, MLDN_STYPE_D3D12_DEVICE, dev);
        MLDN_INIT(MlDnConventions, MLDN_STYPE_CONVENTIONS, conv);
        MLDN_INIT(MlDnContextCreateInfo, MLDN_STYPE_CONTEXT_CREATE_INFO, cci);
        MLDN_INIT(MlDnNegotiation, MLDN_STYPE_NEGOTIATION, neg);
        MlDnInputDesc inputs[SCENE_MAX_PLANES];
        ici.contractVersion = MLDN_CONTRACT_VERSION;
        ici.appName = "mldn sample (D3D12)";
        ici.logCallback = on_log;
        r = mldnCreateInstance(&ici, &instance);
        if (r < MLDN_SUCCESS)
        {
            printf("mldnCreateInstance: %d %s\n", r, mldnGetLastError());
            return 1;
        }
        dev.device = device;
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

    /* ---- The frame loop. */
    for (t = 0; t < scene.frameCount; ++t)
    {
        const SceneFrame* fr = &scene.frames[t];
        D3D12_RESOURCE_BARRIER barriers[SCENE_MAX_PLANES];
        MlDnD3D12Resource resources[SCENE_MAX_PLANES];
        MlDnFrameInput frameInputs[SCENE_MAX_PLANES];
        MLDN_INIT(MlDnD3D12CommandList, MLDN_STYPE_D3D12_COMMAND_LIST, cl);
        MLDN_INIT(MlDnD3D12Resource, MLDN_STYPE_D3D12_RESOURCE, out);
        MLDN_INIT(MlDnFrameDesc, MLDN_STYPE_FRAME_DESC, fd);
        MLDN_INIT(MlDnDispatchResult, MLDN_STYPE_DISPATCH_RESULT, result);
        MLDN_INIT(MlDnD3D12Profiler, MLDN_STYPE_D3D12_PROFILER, dp);
        uint8_t* mapped = NULL;
        D3D12_RANGE none = { 0, 0 };

        /* The game renders its inputs; here they're uploaded. */
        for (k = 0; k < inputCount; ++k)
        {
            const uint32_t p = (uint32_t)inputPlane[k];
            const size_t tight = (size_t)scene.width * scene.planes[p].bytesPerPixel;
            UINT y;
            D3D12_TEXTURE_COPY_LOCATION dst, src;
            for (y = 0; y < rows[p]; ++y)
                memcpy(uploadPtr + footprints[p].Offset + (size_t)footprints[p].Footprint.RowPitch * y,
                       fr->pixels[p] + tight * y, tight);
            if (t > 0)
            {
                barriers[k] = transition(textures[p], D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                                         D3D12_RESOURCE_STATE_COPY_DEST);
                ID3D12GraphicsCommandList_ResourceBarrier(list, 1, &barriers[k]);
            }
            memset(&dst, 0, sizeof(dst));
            dst.pResource = textures[p];
            dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            memset(&src, 0, sizeof(src));
            src.pResource = upload;
            src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src.PlacedFootprint = footprints[p];
            ID3D12GraphicsCommandList_CopyTextureRegion(list, &dst, 0, 0, 0, &src, NULL);
            barriers[k] = transition(textures[p], D3D12_RESOURCE_STATE_COPY_DEST,
                                     D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        }
        ID3D12GraphicsCommandList_ResourceBarrier(list, inputCount, barriers);

        /* MLDN: the frame's inputs and constants, recorded into the game's command list. */
        for (k = 0; k < inputCount; ++k)
        {
            const uint32_t p = (uint32_t)inputPlane[k];
            memset(&resources[k], 0, sizeof(resources[k]));
            resources[k].sType = MLDN_STYPE_D3D12_RESOURCE;
            resources[k].size = sizeof(MlDnD3D12Resource);
            resources[k].resource = textures[p];
            resources[k].state = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
            memset(&frameInputs[k], 0, sizeof(frameInputs[k]));
            frameInputs[k].sType = MLDN_STYPE_FRAME_INPUT;
            frameInputs[k].size = sizeof(MlDnFrameInput);
            frameInputs[k].input = scene.planes[p].inputId;
            frameInputs[k].resource = &resources[k];
        }
        cl.commandList = list;
        out.resource = output;
        out.state = D3D12_RESOURCE_STATE_COMMON;
        fd.commandList = &cl;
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
            dp.queryHeap = queries;
            dp.capacity = PROFILE_QUERIES;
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
            fd.pNext = queries && rep == repeat - 1 ? &dp : NULL;
            if (rep > 0)
                fd.flags &= ~(uint32_t)MLDN_FRAME_FLAG_RESET;
            r = mldnDispatch(context, &fd, &result);
            if (r < MLDN_SUCCESS)
            {
                printf("frame %u: mldnDispatch %d %s\n", t, r, mldnGetLastError());
                return 1;
            }
        }
        if (queries)
        {
            /* --profile: the timestamps the SDK wrote, into the readback buffer */
            uint32_t stages = 0;
            if (mldnGetProfileStages(context, &stages, NULL) == MLDN_SUCCESS && stages > 0)
                ID3D12GraphicsCommandList_ResolveQueryData(list, queries, D3D12_QUERY_TYPE_TIMESTAMP, 0, stages + 1,
                                                           queryReadback, 0);
        }

        /* The sample's check: read the output back. */
        {
            D3D12_RESOURCE_BARRIER b = transition(output, D3D12_RESOURCE_STATE_COMMON,
                                                  D3D12_RESOURCE_STATE_COPY_SOURCE);
            D3D12_TEXTURE_COPY_LOCATION dst, src;
            ID3D12GraphicsCommandList_ResourceBarrier(list, 1, &b);
            memset(&dst, 0, sizeof(dst));
            dst.pResource = readback;
            dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            dst.PlacedFootprint = outFootprint;
            memset(&src, 0, sizeof(src));
            src.pResource = output;
            src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            ID3D12GraphicsCommandList_CopyTextureRegion(list, &dst, 0, 0, 0, &src, NULL);
            b = transition(output, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON);
            ID3D12GraphicsCommandList_ResourceBarrier(list, 1, &b);
        }
        CHECK(ID3D12GraphicsCommandList_Close(list), "close");
        ID3D12CommandQueue_ExecuteCommandLists(queue, 1, (ID3D12CommandList**)&list);
        CHECK(ID3D12CommandQueue_Signal(queue, fence, ++fenceValue), "signal");
        if (ID3D12Fence_GetCompletedValue(fence) < fenceValue)
        {
            ID3D12Fence_SetEventOnCompletion(fence, fenceValue, event);
            WaitForSingleObject(event, INFINITE);
        }
        CHECK(ID3D12Device_GetDeviceRemovedReason(device), "the frame (device removed)");
        CHECK(ID3D12CommandAllocator_Reset(allocator), "allocator reset");
        CHECK(ID3D12GraphicsCommandList_Reset(list, allocator, NULL), "list reset");

        if (queries)
        {
            uint32_t stages = 0;
            uint64_t* ticks = NULL;
            if (mldnGetProfileStages(context, &stages, NULL) == MLDN_SUCCESS && stages > 0 &&
                SUCCEEDED(ID3D12Resource_Map(queryReadback, 0, NULL, (void**)&ticks)))
            {
                profile_add(&prof, context, ticks, ticksPerMs);
                ID3D12Resource_Unmap(queryReadback, 0, &none);
            }
        }
        CHECK(ID3D12Resource_Map(readback, 0, NULL, (void**)&mapped), "map readback");
        read_rgba16f(mapped + outFootprint.Offset, outFootprint.Footprint.RowPitch, outW, outH, outRgb);
        ID3D12Resource_Unmap(readback, 0, &none);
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
            printf("frame %2u: %s, relL2 vs reference %.4f (noisy input %.4f)\n", t,
                   result.upscaler == MLDN_UPSCALER_NONE ? "render resolution" : "upscaled", eo, ei);
        }
        else
            printf("frame %2u: %ux%u (%s)\n", t, result.outputSize.width, result.outputSize.height,
                   result.upscaler == MLDN_UPSCALER_FSR3   ? "FSR 3"
                   : result.upscaler == MLDN_UPSCALER_FSR4 ? "FSR 4"
                                                           : "display stage");

        if (t == 0 || t == 7 || t + 1 == scene.frameCount)
        {
            char path[1024];
            uint8_t* img = (uint8_t*)malloc((size_t)outW * outH * 3 * 3);
            tonemap_rgb(outRgb, img, (size_t)outW * outH, 4.0f);
            snprintf(path, sizeof(path), "%s/d3d12_%s_f%02u.png", outDir, fsr ? "fsr" : display ? "display" : "render", t);
            png_write(path, img, outW, outH);
            if (!display && refPlane >= 0 && t + 1 == scene.frameCount)
            {
                /* input | output | reference */
                const uint32_t w = scene.width, h = scene.height;
                uint8_t* strip = (uint8_t*)malloc((size_t)w * 3 * h * 3);
                uint8_t* tiles[3];
                uint32_t y, j;
                for (j = 0; j < 3; ++j)
                    tiles[j] = (uint8_t*)malloc((size_t)w * h * 3);
                tonemap_rgb(inRgb, tiles[0], (size_t)w * h, 4.0f);
                tonemap_rgb(outRgb, tiles[1], (size_t)w * h, 4.0f);
                tonemap_rgb(refRgb, tiles[2], (size_t)w * h, 4.0f);
                for (y = 0; y < h; ++y)
                    for (j = 0; j < 3; ++j)
                        memcpy(strip + ((size_t)y * w * 3 + (size_t)j * w) * 3, tiles[j] + (size_t)y * w * 3,
                               (size_t)w * 3);
                snprintf(path, sizeof(path), "%s/d3d12_render_strip.png", outDir);
                png_write(path, strip, w * 3, h);
                for (j = 0; j < 3; ++j)
                    free(tiles[j]);
                free(strip);
            }
            free(img);
        }
    }
    if (!display && refPlane >= 0)
        printf("mean relL2 vs reference: %.4f (noisy input %.4f)\n", sumOut / scene.frameCount,
               sumIn / scene.frameCount);
    {
        uint64_t bytes = 0;
        if (mldnGetMemoryUsage(context, &bytes) == MLDN_SUCCESS)
            printf("MLDN memory: %.1f MiB\n", (double)bytes / (1024.0 * 1024.0));
    }
    if (queries)
    {
        profile_print(&prof, "D3D12");
        ID3D12QueryHeap_Release(queries);
        ID3D12Resource_Release(queryReadback);
    }

    if (raw)
        fclose(raw);
    mldnDestroyContext(context);
    mldnDestroyInstance(instance);
    free(outRgb);
    free(refRgb);
    free(inRgb);
    ID3D12Resource_Release(readback);
    ID3D12Resource_Release(output);
    ID3D12Resource_Unmap(upload, 0, NULL);
    ID3D12Resource_Release(upload);
    for (k = 0; k < scene.planeCount; ++k)
        if (textures[k])
            ID3D12Resource_Release(textures[k]);
    CloseHandle(event);
    ID3D12Fence_Release(fence);
    ID3D12GraphicsCommandList_Release(list);
    ID3D12CommandAllocator_Release(allocator);
    ID3D12CommandQueue_Release(queue);
    ID3D12Device_Release(device);
    scene_free(&scene);
    return 0;
}

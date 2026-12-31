// Generated from the MLDN SDK contract -- do not edit.
// MLDN SDK contract 0.1.0 (nr_mldn.dll 0.0.1).
#pragma once

#define MLDN_CONTRACT_VERSION MLDN_MAKE_VERSION(0, 1, 0)
#define MLDN_CONTRACT_VERSION_STRING "0.1.0"
#define MLDN_SDK_RELEASE_STRING "0.0.1"
#define MLDN_DLL_NAME "nr_mldn.dll"

// Longest string the SDK returns, terminator included.
#define MLDN_MAX_STRING 256

// Errors < 0, warnings > 0. Details: the log callback and mldnGetLastError. (since 0.0.1)
typedef enum MlDnResult
{
    MLDN_SUCCESS = 0,
    MLDN_WARN_DEPRECATED = 1,  // A deprecated setting or value was used; it was ignored or mapped as its entry says.
    MLDN_WARN_IGNORED = 2,  // Part of the request was skipped (an unknown sType in a chain, an input the model doesn't use).
    MLDN_WARN_FALLBACK = 3,  // A hint could not be honoured; the SDK chose another path (reported in the result).
    MLDN_WARN_INCOMPLETE = 4,  // An enumeration filled the caller's array and more entries exist.
    MLDN_ERROR_INVALID_ARGUMENT = -1,
    MLDN_ERROR_INCOMPATIBLE_VERSION = -2,  // The client's contract major / minor is not served by this DLL (mldnGetRuntimeInfo gives the range).
    MLDN_ERROR_UNSUPPORTED = -3,  // A valid request this DLL, device or model can't run (a convention or backend this release doesn't implement).
    MLDN_ERROR_NOT_FOUND = -4,  // No such model or setting key.
    MLDN_ERROR_MISSING_INPUT = -5,  // The model requires an input the client did not declare / pass.
    MLDN_ERROR_OUT_OF_MEMORY = -6,
    MLDN_ERROR_DEVICE = -7,  // A graphics API call failed (pipeline creation, allocation on the device).
    MLDN_ERROR_MODEL_INVALID = -8,  // A model blob is malformed, fails its hash, or has an unknown critical chunk.
    MLDN_ERROR_UPSCALER = -9,  // The upscale step failed (FidelityFX context or dispatch).
    MLDN_ERROR_INTERNAL = -10,
    MLDN_RESULT_MAX_ENUM = 0x7FFFFFFF
} MlDnResult;

// sType of every extensible struct. (since 0.0.1)
typedef enum MlDnStructureType
{
    MLDN_STYPE_RUNTIME_INFO = 1,
    MLDN_STYPE_INSTANCE_CREATE_INFO = 2,
    MLDN_STYPE_DEVICE_INFO = 3,
    MLDN_STYPE_MODEL_INFO = 4,
    MLDN_STYPE_CONTEXT_CREATE_INFO = 5,
    MLDN_STYPE_CONVENTIONS = 6,
    MLDN_STYPE_INPUT_DESC = 7,
    MLDN_STYPE_NEGOTIATION = 8,
    MLDN_STYPE_FRAME_DESC = 9,
    MLDN_STYPE_FRAME_INPUT = 10,
    MLDN_STYPE_DISPATCH_RESULT = 11,
    MLDN_STYPE_SETTING_INFO = 12,
    MLDN_STYPE_FFX_ENTRY_POINTS = 13,
    MLDN_STYPE_D3D12_DEVICE = 100,
    MLDN_STYPE_D3D12_RESOURCE = 101,
    MLDN_STYPE_D3D12_COMMAND_LIST = 102,
    MLDN_STYPE_D3D12_PROFILER = 103,
    MLDN_STYPE_VK_DEVICE = 200,
    MLDN_STYPE_VK_IMAGE = 201,
    MLDN_STYPE_VK_COMMAND_BUFFER = 202,
    MLDN_STYPE_VK_DEVICE_REQUIREMENTS = 203,
    MLDN_STYPE_VK_PROFILER = 204,
    MLDN_STRUCTURE_TYPE_MAX_ENUM = 0x7FFFFFFF
} MlDnStructureType;

// (since 0.0.1)
typedef enum MlDnBackend
{
    MLDN_BACKEND_D3D12 = 1,
    MLDN_BACKEND_VULKAN = 2,  // Vulkan 1.3 with synchronization2 and VK_KHR_push_descriptor (mldnVkGetDeviceRequirements). This release runs the model, the display stage and FSR on Vulkan: FSR 4 with the FSR SDK 2.4 Vulkan libraries where the GPU has it, else FSR 3.1.
    MLDN_BACKEND_MAX_ENUM = 0x7FFFFFFF
} MlDnBackend;

// (since 0.0.1)
typedef enum MlDnLogLevel
{
    MLDN_LOG_ERROR = 0,
    MLDN_LOG_WARNING = 1,
    MLDN_LOG_INFO = 2,
    MLDN_LOG_DEBUG = 3,
    MLDN_LOG_LEVEL_MAX_ENUM = 0x7FFFFFFF
} MlDnLogLevel;

// (since 0.0.1)
typedef enum MlDnInstanceFlags
{
    MLDN_INSTANCE_FLAGS_MAX_ENUM = 0x7FFFFFFF
} MlDnInstanceFlags;

// (since 0.0.1)
typedef enum MlDnDeviceFlags
{
    MLDN_DEVICE_FLAG_FP16 = 1,  // Native 16-bit arithmetic.
    MLDN_DEVICE_FLAG_MATRIX_AMD_WMMA = 2,  // RDNA 3+ wave matrix instructions (D3D12: the driver extension).
    MLDN_DEVICE_FLAG_MATRIX_NVIDIA = 4,  // NVIDIA tensor cores (D3D12: CUDA kernels through NVAPI).
    MLDN_DEVICE_FLAG_FIDELITYFX = 8,  // A FidelityFX upscaler is reachable (host entry points, or the FFX loader DLL: amd_fidelityfx_loader_dx12.dll / amd_fidelityfx_dx12.dll on D3D12, amd_fidelityfx_vk.dll on Vulkan).
    MLDN_DEVICE_FLAGS_MAX_ENUM = 0x7FFFFFFF
} MlDnDeviceFlags;

// (since 0.0.1)
typedef enum MlDnModelStatus
{
    MLDN_MODEL_STATUS_STABLE = 0,
    MLDN_MODEL_STATUS_DEPRECATED = 1,  // Still loads; a newer version of the family is recommended.
    MLDN_MODEL_STATUS_MAX_ENUM = 0x7FFFFFFF
} MlDnModelStatus;

// (since 0.0.1)
typedef enum MlDnModelCapabilities
{
    MLDN_MODEL_CAP_DISPLAY_STAGE = 1,  // The model has its own display-resolution stage (upscaler hint MLDN_DISPLAY).
    MLDN_MODEL_CAP_RECURRENT = 2,  // The model keeps a recurrent state across frames.
    MLDN_MODEL_CAPABILITIES_MAX_ENUM = 0x7FFFFFFF
} MlDnModelCapabilities;

// Automatic model choice: MlDnModelSelector.version when family is 0. A DLL older than 0.1.0 treats every value as
// DEFAULT. (since 0.1.0)
typedef enum MlDnModelAuto
{
    MLDN_MODEL_AUTO_DEFAULT = 0,  // The newest stable model of the newest family.
    MLDN_MODEL_AUTO_PREFER_PERFORMANCE = 1,  // The newest stable model picked for performance (MLDN_MODEL_AUTO_ROLE_PERFORMANCE).
    MLDN_MODEL_AUTO_PREFER_QUALITY = 2,  // The newest stable model picked for quality (MLDN_MODEL_AUTO_ROLE_QUALITY).
    MLDN_MODEL_AUTO_MAX_ENUM = 0x7FFFFFFF
} MlDnModelAuto;

// Which automatic choices may pick a model (MlDnModelInfo.autoRoles). (since 0.1.0)
typedef enum MlDnModelAutoRole
{
    MLDN_MODEL_AUTO_ROLE_PERFORMANCE = 1,  // Picked by MLDN_MODEL_AUTO_PREFER_PERFORMANCE.
    MLDN_MODEL_AUTO_ROLE_QUALITY = 2,  // Picked by MLDN_MODEL_AUTO_PREFER_QUALITY.
    MLDN_MODEL_AUTO_ROLE_MAX_ENUM = 0x7FFFFFFF
} MlDnModelAutoRole;

// (since 0.0.1)
typedef enum MlDnVerdict
{
    MLDN_VERDICT_COMPATIBLE = 0,
    MLDN_VERDICT_NEEDS_NEWER_CONTRACT = 1,  // The model uses inputs / settings defined after the client's contract version.
    MLDN_VERDICT_DEVICE_UNSUPPORTED = 2,  // The device lacks something the model needs.
    MLDN_VERDICT_MAX_ENUM = 0x7FFFFFFF
} MlDnVerdict;

// The input catalog; the semantics of each id are in the 'inputs' section and INTEGRATION.md. (since 0.0.1)
typedef enum MlDnInputId
{
    MLDN_INPUT_COLOR = 1,
    MLDN_INPUT_DIFFUSE_ALBEDO = 2,
    MLDN_INPUT_SPECULAR_ALBEDO = 3,
    MLDN_INPUT_NORMALS = 4,
    MLDN_INPUT_ROUGHNESS = 5,
    MLDN_INPUT_DEPTH = 6,
    MLDN_INPUT_MOTION = 7,
    MLDN_INPUT_SPECULAR_HIT_DISTANCE = 8,
    MLDN_INPUT_MATERIAL_FLAGS = 18,
    MLDN_INPUT_MATERIAL_ID = 19,
    MLDN_INPUT_SPECULAR_MOTION = 20,
    MLDN_INPUT_DISOCCLUSION = 21,
    MLDN_INPUT_DIFFUSE_HIT_DISTANCE = 22,
    MLDN_INPUT_REFLECTED_ALBEDO = 23,
    MLDN_INPUT_COLOR_BIAS_MASK = 24,
    MLDN_INPUT_TRANSPARENCY_LAYER = 25,
    MLDN_INPUT_TRANSPARENCY_HINT = 26,
    MLDN_INPUT_TRANSPARENCY_COMPOSITION_MASK = 27,
    MLDN_INPUT_SHADOW_HINT = 28,
    MLDN_INPUT_REFLECTION_HINT = 29,
    MLDN_INPUT_RESPONSIVITY_MASK = 30,
    MLDN_INPUT_COLOR_BEFORE_TRANSPARENCY = 31,  // (since 0.1.0)
    MLDN_INPUT_SSS_GUIDE = 32,  // (since 0.1.0)
    MLDN_INPUT_ID_MAX_ENUM = 0x7FFFFFFF
} MlDnInputId;

// What a model does with an input. (since 0.0.1)
typedef enum MlDnInputUsage
{
    MLDN_INPUT_USAGE_UNUSED = 0,
    MLDN_INPUT_USAGE_REQUIRED = 1,
    MLDN_INPUT_USAGE_OPTIONAL = 2,  // Used when provided; derived or done without otherwise.
    MLDN_INPUT_USAGE_MAX_ENUM = 0x7FFFFFFF
} MlDnInputUsage;

// What happens when a client provides an input. (since 0.0.1)
typedef enum MlDnInputPolicy
{
    MLDN_INPUT_POLICY_CORE = 0,  // Consumed directly.
    MLDN_INPUT_POLICY_COMBINE = 1,  // Merged with the SDK's own derivation, where a setting turns that on; used alone otherwise.
    MLDN_INPUT_POLICY_REPLACE = 2,  // The client's value is used instead of the derivation, which runs only when absent.
    MLDN_INPUT_POLICY_FEATURE = 3,  // Fed to models trained on it, recorded by capture; nothing is derived.
    MLDN_INPUT_POLICY_MAX_ENUM = 0x7FFFFFFF
} MlDnInputPolicy;

// Per input, the outcome of the negotiation at context creation. (since 0.0.1)
typedef enum MlDnInputStatus
{
    MLDN_INPUT_STATUS_USED = 0,
    MLDN_INPUT_STATUS_DERIVED = 1,  // Not provided; the SDK derives it, where a setting turns that on.
    MLDN_INPUT_STATUS_COMBINED = 2,  // Provided and merged with the SDK's own derivation, or used alone where that is off.
    MLDN_INPUT_STATUS_IGNORED = 3,  // Provided; the model doesn't use it (not copied; capture still records it).
    MLDN_INPUT_STATUS_ABSENT = 4,  // Optional, not provided, nothing derived.
    MLDN_INPUT_STATUS_MISSING_REQUIRED = 5,  // Required and not provided: context creation failed.
    MLDN_INPUT_STATUS_MAX_ENUM = 0x7FFFFFFF
} MlDnInputStatus;

// The upscale step. A hint; the SDK reports what it chose. (since 0.0.1)
typedef enum MlDnUpscaler
{
    MLDN_UPSCALER_AUTO = 0,  // The newest FSR the FidelityFX loader offers on this device, else the model's display stage, else NONE.
    MLDN_UPSCALER_FSR4 = 1,
    MLDN_UPSCALER_FSR3 = 2,
    MLDN_UPSCALER_MLDN_DISPLAY = 3,  // The model's own display stage (MLDN_MODEL_CAP_DISPLAY_STAGE).
    MLDN_UPSCALER_NONE = 4,  // No upscale: the render-resolution denoised colour (COLOR's convention, jittered, pre-exposed) for a game that runs its own upscaler or frame generation.
    MLDN_UPSCALER_MAX_ENUM = 0x7FFFFFFF
} MlDnUpscaler;

// (since 0.0.1)
typedef enum MlDnMotionUnits
{
    MLDN_MOTION_UNITS_PIXELS = 0,  // Render pixels after motionVectorScale (DLSS convention).
    MLDN_MOTION_UNITS_UV = 1,  // Fractions of the render size after motionVectorScale.
    MLDN_MOTION_UNITS_MAX_ENUM = 0x7FFFFFFF
} MlDnMotionUnits;

// (since 0.0.1)
typedef enum MlDnMotionDirection
{
    MLDN_MOTION_CURRENT_TO_PREVIOUS = 0,  // current position + motion = previous position (DLSS convention).
    MLDN_MOTION_PREVIOUS_TO_CURRENT = 1,
    MLDN_MOTION_DIRECTION_MAX_ENUM = 0x7FFFFFFF
} MlDnMotionDirection;

// (since 0.0.1)
typedef enum MlDnDepthType
{
    MLDN_DEPTH_HARDWARE = 0,  // Device depth, linearised with viewToClip. Its direction is MlDnConventions.depthDirection; an infinite far plane is read from viewToClip.
    MLDN_DEPTH_LINEAR_VIEW_Z = 1,  // Positive linear view-space depth in world units.
    MLDN_DEPTH_TYPE_MAX_ENUM = 0x7FFFFFFF
} MlDnDepthType;

// Which way hardware depth runs. The client states it (a DLSS title: its DepthInverted flag); the SDK hands it to the
// upscaler as given and never infers it from viewToClip. (since 0.0.1)
typedef enum MlDnDepthDirection
{
    MLDN_DEPTH_DIRECTION_REVERSED = 0,  // 1 at the near plane, falling with distance (reversed Z).
    MLDN_DEPTH_DIRECTION_STANDARD = 1,  // 0 at the near plane, rising with distance.
    MLDN_DEPTH_DIRECTION_MAX_ENUM = 0x7FFFFFFF
} MlDnDepthDirection;

// (since 0.0.1)
typedef enum MlDnNormalsSpace
{
    MLDN_NORMALS_SPACE_WORLD = 0,  // World space; rotated into view space with worldToView (the DLSS convention).
    MLDN_NORMALS_SPACE_VIEW = 1,
    MLDN_NORMALS_SPACE_MAX_ENUM = 0x7FFFFFFF
} MlDnNormalsSpace;

// (since 0.0.1)
typedef enum MlDnNormalsEncoding
{
    MLDN_NORMALS_ENCODING_AUTO = 0,  // By format: UNORM formats decode as x * 2 - 1, float formats as is.
    MLDN_NORMALS_ENCODING_OCTAHEDRAL = 1,  // Signed octahedral in .xy.
    MLDN_NORMALS_ENCODING_MAX_ENUM = 0x7FFFFFFF
} MlDnNormalsEncoding;

// (since 0.0.1)
typedef enum MlDnRoughnessSource
{
    MLDN_ROUGHNESS_SOURCE_TEXTURE = 0,  // MLDN_INPUT_ROUGHNESS, channel .x.
    MLDN_ROUGHNESS_SOURCE_NORMALS_W = 1,  // MLDN_INPUT_NORMALS channel .w (DLSS Roughness.Mode 1).
    MLDN_ROUGHNESS_SOURCE_MAX_ENUM = 0x7FFFFFFF
} MlDnRoughnessSource;

// (since 0.0.1)
typedef enum MlDnRoughnessConvention
{
    MLDN_ROUGHNESS_PERCEPTUAL = 0,  // Linear (authoring) roughness, as DLSS RR takes it.
    MLDN_ROUGHNESS_ALPHA = 1,  // GGX alpha = perceptual^2.
    MLDN_ROUGHNESS_CONVENTION_MAX_ENUM = 0x7FFFFFFF
} MlDnRoughnessConvention;

// (since 0.0.1)
typedef enum MlDnAlbedoEncoding
{
    MLDN_ALBEDO_LINEAR = 0,
    MLDN_ALBEDO_SQRT = 1,  // sqrt-encoded (AMD Ray Regeneration's default).
    MLDN_ALBEDO_ENCODING_MAX_ENUM = 0x7FFFFFFF
} MlDnAlbedoEncoding;

// (since 0.0.1)
typedef enum MlDnMatrixLayout
{
    MLDN_MATRIX_ROW_MAJOR = 0,  // float[16] as NGX passes them.
    MLDN_MATRIX_COLUMN_MAJOR = 1,
    MLDN_MATRIX_LAYOUT_MAX_ENUM = 0x7FFFFFFF
} MlDnMatrixLayout;

// (since 0.0.1)
typedef enum MlDnFrameFlags
{
    MLDN_FRAME_FLAG_RESET = 1,  // Drop every history (the denoiser's and the upscaler's).
    MLDN_FRAME_FLAG_HAS_WORLD_TO_VIEW = 2,
    MLDN_FRAME_FLAG_HAS_VIEW_TO_CLIP = 4,
    MLDN_FRAME_FLAGS_MAX_ENUM = 0x7FFFFFFF
} MlDnFrameFlags;

// (since 0.0.1)
typedef enum MlDnSettingType
{
    MLDN_SETTING_TYPE_BOOL = 0,
    MLDN_SETTING_TYPE_INT = 1,
    MLDN_SETTING_TYPE_FLOAT = 2,
    MLDN_SETTING_TYPE_ENUM = 3,
    MLDN_SETTING_TYPE_MAX_ENUM = 0x7FFFFFFF
} MlDnSettingType;

// (since 0.0.1)
typedef enum MlDnSettingCategory
{
    MLDN_SETTING_CATEGORY_USER = 0,  // Safe to expose to players.
    MLDN_SETTING_CATEGORY_TUNING = 1,  // A model's tuning keys; not served by the public DLL (developer builds only).
    MLDN_SETTING_CATEGORY_DEBUG = 2,  // Debug views and validation switches; not served by the public DLL (developer builds only).
    MLDN_SETTING_CATEGORY_MAX_ENUM = 0x7FFFFFFF
} MlDnSettingCategory;

// (since 0.0.1)
typedef enum MlDnSettingFlags
{
    MLDN_SETTING_FLAG_RESETS_HISTORY = 1,  // A change drops the history at the next dispatch.
    MLDN_SETTING_FLAG_REQUIRES_RECREATE = 2,  // Takes effect at the next mldnCreateContext / mldnSetModel (mldnSetModel with the current model rebuilds it; sdk.* values carry over).
    MLDN_SETTING_FLAGS_MAX_ENUM = 0x7FFFFFFF
} MlDnSettingFlags;

// (since 0.0.1, frozen: never changes)
typedef struct MlDnExtent2D
{
    uint32_t width;
    uint32_t height;
} MlDnExtent2D;

// family 0 = automatic: version is then an MlDnModelAuto preference (0 = the default model, the newest stable model
// of the newest family). family != 0 = explicit: that family, version 0 = its newest stable version, else that exact
// version. (since 0.0.1, frozen: never changes)
typedef struct MlDnModelSelector
{
    uint32_t family;  // Model major, e.g. 7 for v7; 0 = automatic.
    uint32_t version;  // MLDN_MAKE_VERSION packed, or 0; with family 0, an MlDnModelAuto value.
} MlDnModelSelector;

// (since 0.0.1, frozen: never changes)
typedef struct MlDnModelInput
{
    uint32_t input;  // MlDnInputId
    uint32_t usage;  // MlDnInputUsage
} MlDnModelInput;

// (since 0.0.1, frozen: never changes)
typedef struct MlDnInputOutcome
{
    uint32_t input;  // MlDnInputId
    uint32_t status;  // MlDnInputStatus
} MlDnInputOutcome;

// (since 0.0.1)
typedef struct MlDnRuntimeInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t sdkVersion;  // The DLL release (MLDN_MAKE_VERSION).
    uint32_t contractVersion;  // The newest contract this DLL serves.
    uint32_t minContractVersion;  // The oldest contract this DLL serves (same major).
    uint32_t modelCount;  // Embedded model versions.
    const char* build;  // Build description, DLL-owned.
} MlDnRuntimeInfo;

// (since 0.0.1)
typedef struct MlDnInstanceCreateInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t contractVersion;  // MLDN_CONTRACT_VERSION as the client compiled it.
    uint32_t flags;  // MlDnInstanceFlags
    const char* appName;
    uint32_t appVersion;
    const char* engineName;
    uint32_t engineVersion;
    PFN_mldnLogCallback logCallback;  // Optional; called from any thread that calls into the SDK.
    void* logUserData;
} MlDnInstanceCreateInfo;

// (since 0.0.1)
typedef struct MlDnDeviceInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t backend;  // MlDnBackend
    uint32_t vendorId;
    uint32_t deviceId;
    uint32_t flags;  // MlDnDeviceFlags
    const char* deviceName;  // Instance-owned.
} MlDnDeviceInfo;

// Strings and arrays are owned by the instance and valid until it is destroyed. (since 0.0.1)
typedef struct MlDnModelInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    MlDnModelSelector id;  // family + exact version.
    uint32_t status;  // MlDnModelStatus
    uint32_t minContract;  // The contract version that defines everything the model uses.
    uint32_t capabilities;  // MlDnModelCapabilities
    uint32_t verdict;  // MlDnVerdict for this client (and device, when one was passed).
    const char* build;  // The model version's build identifier (informational, for logs and bug reports).
    const char* hash;  // SHA-256 of the graph payload (with the model's extra payloads, if any), hex.
    const char* displayName;
    const char* verdictReason;  // Why not compatible; empty when compatible.
    MlDnExtent2D maxRenderSize;  // 0 x 0 = no limit.
    float costMs1080p;  // Estimated GPU ms at 1080p output on this device class; 0 = unknown.
    float costMs1440p;
    uint32_t inputCount;
    const MlDnModelInput* inputs;  // Every catalog input with this model's usage.
    uint32_t settingCount;  // Settings of this model version: the sdk.* keys and the version's tunables (mldnEnumerateSettings on a context lists them with values). A version with no tunables runs its defaults.
    uint32_t autoRoles;  // MlDnModelAutoRole: the automatic choices that may pick this model (since 0.1.0).
} MlDnModelInfo;

// Chain on MlDnContextCreateInfo. Absent = all zero values: the conventions of DLSS Ray Reconstruction titles,
// reversed-Z hardware depth included. (since 0.0.1)
typedef struct MlDnConventions
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t motionUnits;  // MlDnMotionUnits
    uint32_t motionDirection;  // MlDnMotionDirection
    uint32_t depthType;  // MlDnDepthType
    uint32_t normalsSpace;  // MlDnNormalsSpace
    uint32_t normalsEncoding;  // MlDnNormalsEncoding
    uint32_t roughnessSource;  // MlDnRoughnessSource
    uint32_t roughnessConvention;  // MlDnRoughnessConvention
    uint32_t albedoEncoding;  // MlDnAlbedoEncoding
    uint32_t matrixLayout;  // MlDnMatrixLayout
    float unitsToMeters;  // World units per meter for hit distances and linear depth; 0 = 1.
    uint32_t depthDirection;  // MlDnDepthDirection, with MLDN_DEPTH_HARDWARE: the upscaler's depth direction.
} MlDnConventions;

// One provided input, declared at context creation. Arrays of extensible structs are strided by the first element's
// size. (since 0.0.1)
typedef struct MlDnInputDesc
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t input;  // MlDnInputId
    uint32_t format;  // Backend format (DXGI_FORMAT / VkFormat) the SDK reads it as; 0 = the resource's own format each frame.
} MlDnInputDesc;

// Chain: MlDnConventions, MlDnFfxEntryPoints. (since 0.0.1)
typedef struct MlDnContextCreateInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    const void* device;  // MlDnD3D12Device or MlDnVkDevice.
    MlDnModelSelector model;
    MlDnExtent2D maxRenderSize;
    MlDnExtent2D maxDisplaySize;
    uint32_t upscalerHint;  // MlDnUpscaler
    uint32_t flags;  // Reserved, 0.
    uint32_t inputCount;
    const MlDnInputDesc* inputs;  // The inputs the client will pass every frame.
} MlDnContextCreateInfo;

// Arrays are owned by the context and valid until the next mldnSetModel / destroy. (since 0.0.1)
typedef struct MlDnNegotiation
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    MlDnModelSelector model;  // The model version chosen.
    uint32_t upscaler;  // MlDnUpscaler chosen (never AUTO).
    const char* upscalerName;  // e.g. "FSR 4.0.3" once known; context-owned.
    uint32_t inputCount;
    const MlDnInputOutcome* inputs;  // Every catalog input with its status.
    uint32_t ignoredSTypeCount;
    const uint32_t* ignoredSTypes;  // sTypes in the create chain this DLL skipped.
} MlDnNegotiation;

// (since 0.0.1)
typedef struct MlDnFrameInput
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t input;  // MlDnInputId
    uint32_t x;  // Subrect base: the render rect's top-left inside the resource.
    uint32_t y;
    const void* resource;  // MlDnD3D12Resource or MlDnVkImage; null = absent this frame.
} MlDnFrameInput;

// Chain: MlDnD3D12Profiler or MlDnVkProfiler. (since 0.0.1)
typedef struct MlDnFrameDesc
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    const void* commandList;  // MlDnD3D12CommandList or MlDnVkCommandBuffer, recording.
    MlDnExtent2D renderSize;
    MlDnExtent2D displaySize;
    uint32_t flags;  // MlDnFrameFlags
    uint32_t frameIndex;
    float frameTimeDeltaMs;  // 0 = 16.7.
    float jitterX;  // Sample offset in render pixels: render sample i sits at i + 0.5 - jitter.
    float jitterY;
    float motionVectorScaleX;  // 1 = the motion texture already holds the conventions' units.
    float motionVectorScaleY;
    float preExposure;  // COLOR arrives multiplied by it; the output leaves the same way. 0 = 1.
    float exposure;  // Upscaler exposure; 0 = auto (or exposureTexture).
    const void* exposureTexture;  // Optional 1x1 resource.
    float worldToView[16];
    float viewToClip[16];  // Unjittered.
    uint32_t inputCount;
    const MlDnFrameInput* inputs;
    const void* output;  // Optional client output (D3D12: UAV-capable; Vulkan: TRANSFER_DST usage, 8-byte texels such as R16G16B16A16_SFLOAT; display size, or render size with MLDN_UPSCALER_NONE); null = the SDK's own.
} MlDnFrameDesc;

// (since 0.0.1)
typedef struct MlDnDispatchResult
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    const void* output;  // The written image: the client's output, or the SDK's (MlDnD3D12Resource or MlDnVkImage, context-owned, valid until the next dispatch), left in the state / layout it names.
    MlDnExtent2D outputSize;
    uint32_t upscaler;  // MlDnUpscaler that ran.
} MlDnDispatchResult;

// Strings and arrays are context-owned. (since 0.0.1)
typedef struct MlDnSettingInfo
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    const char* key;  // Dotted key: sdk.* model-independent, v<N>.* the model family's.
    uint32_t type;  // MlDnSettingType
    uint32_t category;  // MlDnSettingCategory
    uint32_t flags;  // MlDnSettingFlags
    uint32_t since;  // Contract version (sdk.*) or model version (family keys), packed.
    uint32_t deprecated;  // Packed version it was deprecated in; 0 = current.
    double minValue;
    double maxValue;
    double defaultValue;  // This model version's default.
    double value;  // The context's current value.
    const char* unit;  // frames, px, ratio, percent, sigma, or empty.
    const char* label;  // Menu label.
    const char* description;
    uint32_t enumCount;
    const char* const* enumNames;
    const int32_t* enumValues;
} MlDnSettingInfo;

// Chain on MlDnContextCreateInfo: the host's FidelityFX API entry points (ffx_api.h signatures), of the library for
// the context's API (D3D12 or Vulkan). Absent: the SDK loads the FFX DLL itself. (since 0.0.1)
typedef struct MlDnFfxEntryPoints
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    void* createContext;
    void* destroyContext;
    void* configure;
    void* query;
    void* dispatch;
} MlDnFfxEntryPoints;

#if MLDN_LAYOUT_ASSERTS
MLDN_STATIC_ASSERT(sizeof(MlDnExtent2D) == 8, MlDnExtent2D_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnExtent2D, width) == 0, MlDnExtent2D_width);
MLDN_STATIC_ASSERT(offsetof(MlDnExtent2D, height) == 4, MlDnExtent2D_height);
MLDN_STATIC_ASSERT(sizeof(MlDnModelSelector) == 8, MlDnModelSelector_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnModelSelector, family) == 0, MlDnModelSelector_family);
MLDN_STATIC_ASSERT(offsetof(MlDnModelSelector, version) == 4, MlDnModelSelector_version);
MLDN_STATIC_ASSERT(sizeof(MlDnModelInput) == 8, MlDnModelInput_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInput, input) == 0, MlDnModelInput_input);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInput, usage) == 4, MlDnModelInput_usage);
MLDN_STATIC_ASSERT(sizeof(MlDnInputOutcome) == 8, MlDnInputOutcome_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnInputOutcome, input) == 0, MlDnInputOutcome_input);
MLDN_STATIC_ASSERT(offsetof(MlDnInputOutcome, status) == 4, MlDnInputOutcome_status);
MLDN_STATIC_ASSERT(sizeof(MlDnRuntimeInfo) == 40, MlDnRuntimeInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, sType) == 0, MlDnRuntimeInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, size) == 4, MlDnRuntimeInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, pNext) == 8, MlDnRuntimeInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, sdkVersion) == 16, MlDnRuntimeInfo_sdkVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, contractVersion) == 20, MlDnRuntimeInfo_contractVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, minContractVersion) == 24, MlDnRuntimeInfo_minContractVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, modelCount) == 28, MlDnRuntimeInfo_modelCount);
MLDN_STATIC_ASSERT(offsetof(MlDnRuntimeInfo, build) == 32, MlDnRuntimeInfo_build);
MLDN_STATIC_ASSERT(sizeof(MlDnInstanceCreateInfo) == 72, MlDnInstanceCreateInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, sType) == 0, MlDnInstanceCreateInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, size) == 4, MlDnInstanceCreateInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, pNext) == 8, MlDnInstanceCreateInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, contractVersion) == 16, MlDnInstanceCreateInfo_contractVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, flags) == 20, MlDnInstanceCreateInfo_flags);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, appName) == 24, MlDnInstanceCreateInfo_appName);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, appVersion) == 32, MlDnInstanceCreateInfo_appVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, engineName) == 40, MlDnInstanceCreateInfo_engineName);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, engineVersion) == 48, MlDnInstanceCreateInfo_engineVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, logCallback) == 56, MlDnInstanceCreateInfo_logCallback);
MLDN_STATIC_ASSERT(offsetof(MlDnInstanceCreateInfo, logUserData) == 64, MlDnInstanceCreateInfo_logUserData);
MLDN_STATIC_ASSERT(sizeof(MlDnDeviceInfo) == 40, MlDnDeviceInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, sType) == 0, MlDnDeviceInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, size) == 4, MlDnDeviceInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, pNext) == 8, MlDnDeviceInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, backend) == 16, MlDnDeviceInfo_backend);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, vendorId) == 20, MlDnDeviceInfo_vendorId);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, deviceId) == 24, MlDnDeviceInfo_deviceId);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, flags) == 28, MlDnDeviceInfo_flags);
MLDN_STATIC_ASSERT(offsetof(MlDnDeviceInfo, deviceName) == 32, MlDnDeviceInfo_deviceName);
MLDN_STATIC_ASSERT(sizeof(MlDnModelInfo) == 112, MlDnModelInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, sType) == 0, MlDnModelInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, size) == 4, MlDnModelInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, pNext) == 8, MlDnModelInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, id) == 16, MlDnModelInfo_id);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, status) == 24, MlDnModelInfo_status);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, minContract) == 28, MlDnModelInfo_minContract);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, capabilities) == 32, MlDnModelInfo_capabilities);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, verdict) == 36, MlDnModelInfo_verdict);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, build) == 40, MlDnModelInfo_build);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, hash) == 48, MlDnModelInfo_hash);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, displayName) == 56, MlDnModelInfo_displayName);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, verdictReason) == 64, MlDnModelInfo_verdictReason);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, maxRenderSize) == 72, MlDnModelInfo_maxRenderSize);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, costMs1080p) == 80, MlDnModelInfo_costMs1080p);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, costMs1440p) == 84, MlDnModelInfo_costMs1440p);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, inputCount) == 88, MlDnModelInfo_inputCount);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, inputs) == 96, MlDnModelInfo_inputs);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, settingCount) == 104, MlDnModelInfo_settingCount);
MLDN_STATIC_ASSERT(offsetof(MlDnModelInfo, autoRoles) == 108, MlDnModelInfo_autoRoles);
MLDN_STATIC_ASSERT(sizeof(MlDnConventions) == 64, MlDnConventions_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, sType) == 0, MlDnConventions_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, size) == 4, MlDnConventions_size);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, pNext) == 8, MlDnConventions_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, motionUnits) == 16, MlDnConventions_motionUnits);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, motionDirection) == 20, MlDnConventions_motionDirection);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, depthType) == 24, MlDnConventions_depthType);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, normalsSpace) == 28, MlDnConventions_normalsSpace);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, normalsEncoding) == 32, MlDnConventions_normalsEncoding);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, roughnessSource) == 36, MlDnConventions_roughnessSource);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, roughnessConvention) == 40, MlDnConventions_roughnessConvention);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, albedoEncoding) == 44, MlDnConventions_albedoEncoding);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, matrixLayout) == 48, MlDnConventions_matrixLayout);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, unitsToMeters) == 52, MlDnConventions_unitsToMeters);
MLDN_STATIC_ASSERT(offsetof(MlDnConventions, depthDirection) == 56, MlDnConventions_depthDirection);
MLDN_STATIC_ASSERT(sizeof(MlDnInputDesc) == 24, MlDnInputDesc_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnInputDesc, sType) == 0, MlDnInputDesc_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnInputDesc, size) == 4, MlDnInputDesc_size);
MLDN_STATIC_ASSERT(offsetof(MlDnInputDesc, pNext) == 8, MlDnInputDesc_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnInputDesc, input) == 16, MlDnInputDesc_input);
MLDN_STATIC_ASSERT(offsetof(MlDnInputDesc, format) == 20, MlDnInputDesc_format);
MLDN_STATIC_ASSERT(sizeof(MlDnContextCreateInfo) == 72, MlDnContextCreateInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, sType) == 0, MlDnContextCreateInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, size) == 4, MlDnContextCreateInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, pNext) == 8, MlDnContextCreateInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, device) == 16, MlDnContextCreateInfo_device);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, model) == 24, MlDnContextCreateInfo_model);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, maxRenderSize) == 32, MlDnContextCreateInfo_maxRenderSize);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, maxDisplaySize) == 40, MlDnContextCreateInfo_maxDisplaySize);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, upscalerHint) == 48, MlDnContextCreateInfo_upscalerHint);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, flags) == 52, MlDnContextCreateInfo_flags);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, inputCount) == 56, MlDnContextCreateInfo_inputCount);
MLDN_STATIC_ASSERT(offsetof(MlDnContextCreateInfo, inputs) == 64, MlDnContextCreateInfo_inputs);
MLDN_STATIC_ASSERT(sizeof(MlDnNegotiation) == 72, MlDnNegotiation_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, sType) == 0, MlDnNegotiation_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, size) == 4, MlDnNegotiation_size);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, pNext) == 8, MlDnNegotiation_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, model) == 16, MlDnNegotiation_model);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, upscaler) == 24, MlDnNegotiation_upscaler);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, upscalerName) == 32, MlDnNegotiation_upscalerName);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, inputCount) == 40, MlDnNegotiation_inputCount);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, inputs) == 48, MlDnNegotiation_inputs);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, ignoredSTypeCount) == 56, MlDnNegotiation_ignoredSTypeCount);
MLDN_STATIC_ASSERT(offsetof(MlDnNegotiation, ignoredSTypes) == 64, MlDnNegotiation_ignoredSTypes);
MLDN_STATIC_ASSERT(sizeof(MlDnFrameInput) == 40, MlDnFrameInput_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, sType) == 0, MlDnFrameInput_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, size) == 4, MlDnFrameInput_size);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, pNext) == 8, MlDnFrameInput_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, input) == 16, MlDnFrameInput_input);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, x) == 20, MlDnFrameInput_x);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, y) == 24, MlDnFrameInput_y);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameInput, resource) == 32, MlDnFrameInput_resource);
MLDN_STATIC_ASSERT(sizeof(MlDnFrameDesc) == 240, MlDnFrameDesc_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, sType) == 0, MlDnFrameDesc_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, size) == 4, MlDnFrameDesc_size);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, pNext) == 8, MlDnFrameDesc_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, commandList) == 16, MlDnFrameDesc_commandList);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, renderSize) == 24, MlDnFrameDesc_renderSize);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, displaySize) == 32, MlDnFrameDesc_displaySize);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, flags) == 40, MlDnFrameDesc_flags);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, frameIndex) == 44, MlDnFrameDesc_frameIndex);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, frameTimeDeltaMs) == 48, MlDnFrameDesc_frameTimeDeltaMs);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, jitterX) == 52, MlDnFrameDesc_jitterX);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, jitterY) == 56, MlDnFrameDesc_jitterY);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, motionVectorScaleX) == 60, MlDnFrameDesc_motionVectorScaleX);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, motionVectorScaleY) == 64, MlDnFrameDesc_motionVectorScaleY);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, preExposure) == 68, MlDnFrameDesc_preExposure);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, exposure) == 72, MlDnFrameDesc_exposure);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, exposureTexture) == 80, MlDnFrameDesc_exposureTexture);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, worldToView) == 88, MlDnFrameDesc_worldToView);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, viewToClip) == 152, MlDnFrameDesc_viewToClip);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, inputCount) == 216, MlDnFrameDesc_inputCount);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, inputs) == 224, MlDnFrameDesc_inputs);
MLDN_STATIC_ASSERT(offsetof(MlDnFrameDesc, output) == 232, MlDnFrameDesc_output);
MLDN_STATIC_ASSERT(sizeof(MlDnDispatchResult) == 40, MlDnDispatchResult_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, sType) == 0, MlDnDispatchResult_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, size) == 4, MlDnDispatchResult_size);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, pNext) == 8, MlDnDispatchResult_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, output) == 16, MlDnDispatchResult_output);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, outputSize) == 24, MlDnDispatchResult_outputSize);
MLDN_STATIC_ASSERT(offsetof(MlDnDispatchResult, upscaler) == 32, MlDnDispatchResult_upscaler);
MLDN_STATIC_ASSERT(sizeof(MlDnSettingInfo) == 128, MlDnSettingInfo_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, sType) == 0, MlDnSettingInfo_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, size) == 4, MlDnSettingInfo_size);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, pNext) == 8, MlDnSettingInfo_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, key) == 16, MlDnSettingInfo_key);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, type) == 24, MlDnSettingInfo_type);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, category) == 28, MlDnSettingInfo_category);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, flags) == 32, MlDnSettingInfo_flags);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, since) == 36, MlDnSettingInfo_since);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, deprecated) == 40, MlDnSettingInfo_deprecated);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, minValue) == 48, MlDnSettingInfo_minValue);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, maxValue) == 56, MlDnSettingInfo_maxValue);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, defaultValue) == 64, MlDnSettingInfo_defaultValue);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, value) == 72, MlDnSettingInfo_value);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, unit) == 80, MlDnSettingInfo_unit);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, label) == 88, MlDnSettingInfo_label);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, description) == 96, MlDnSettingInfo_description);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, enumCount) == 104, MlDnSettingInfo_enumCount);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, enumNames) == 112, MlDnSettingInfo_enumNames);
MLDN_STATIC_ASSERT(offsetof(MlDnSettingInfo, enumValues) == 120, MlDnSettingInfo_enumValues);
MLDN_STATIC_ASSERT(sizeof(MlDnFfxEntryPoints) == 56, MlDnFfxEntryPoints_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, sType) == 0, MlDnFfxEntryPoints_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, size) == 4, MlDnFfxEntryPoints_size);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, pNext) == 8, MlDnFfxEntryPoints_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, createContext) == 16, MlDnFfxEntryPoints_createContext);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, destroyContext) == 24, MlDnFfxEntryPoints_destroyContext);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, configure) == 32, MlDnFfxEntryPoints_configure);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, query) == 40, MlDnFfxEntryPoints_query);
MLDN_STATIC_ASSERT(offsetof(MlDnFfxEntryPoints, dispatch) == 48, MlDnFfxEntryPoints_dispatch);
#endif

// Needs no instance; the loader checks it first. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnGetRuntimeInfo)(MlDnRuntimeInfo* info);
// The calling thread's last error message (UTF-8, DLL-owned, valid until its next call). (since 0.0.1)
typedef const char*(MLDN_CALL* PFN_mldnGetLastError)(void);
// (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnCreateInstance)(const MlDnInstanceCreateInfo* info, MlDnInstance* instance);
// (since 0.0.1)
typedef void(MLDN_CALL* PFN_mldnDestroyInstance)(MlDnInstance instance);
// (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnQueryDevice)(MlDnInstance instance, const void* device, MlDnDeviceInfo* info);
// models null: count = how many. Otherwise fills up to *count (each element's sType / size set by the caller). (since
// 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnEnumerateModels)(MlDnInstance instance, const void* device, uint32_t* count, MlDnModelInfo* models);
// (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnCreateContext)(MlDnInstance instance, const MlDnContextCreateInfo* info, MlDnContext* context, MlDnNegotiation* negotiation);
// The GPU must have finished the context's work. (since 0.0.1)
typedef void(MLDN_CALL* PFN_mldnDestroyContext)(MlDnContext context);
// (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnGetNegotiation)(MlDnContext context, MlDnNegotiation* negotiation);
// Swap the model (the current one: rebuild it); sizes kept, history dropped, negotiation re-run. The family keys
// reset to the new version's defaults; the sdk.* keys keep the client's values (the hint and every changed one), so
// their REQUIRES_RECREATE keys take effect. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnSetModel)(MlDnContext context, MlDnModelSelector model, MlDnNegotiation* negotiation);
// (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnDispatch)(MlDnContext context, const MlDnFrameDesc* frame, MlDnDispatchResult* result);
// (since 0.0.1)
typedef void(MLDN_CALL* PFN_mldnResetHistory)(MlDnContext context);
// The sdk.* keys, then the model version's tunables (models[].tunables). (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnEnumerateSettings)(MlDnContext context, uint32_t* count, MlDnSettingInfo* settings);
// bool / enum / int as double. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnGetSetting)(MlDnContext context, const char* key, double* value);
// Clamped to the range; enums must be a listed value. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnSetSetting)(MlDnContext context, const char* key, double value);
// Every setting back to the model version's default. (since 0.0.1)
typedef void(MLDN_CALL* PFN_mldnResetSettings)(MlDnContext context);
// An estimate of the GPU memory the context holds: the allocation size of every resource it created (histories,
// intermediates, weights, upload rings; retired ones until they are freed). FidelityFX's own resources are not
// included. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnGetMemoryUsage)(MlDnContext context, uint64_t* bytes);
// The stages the last profiled dispatch timed, in order: names[i] lies between timestamps i and i + 1, so count is
// one fewer than the timestamps written. names null: count only. The strings are context-owned and valid until the
// next dispatch. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnGetProfileStages)(MlDnContext context, uint32_t* count, const char** names);

#ifndef MLDN_NO_PROTOTYPES
MLDN_API MlDnResult MLDN_CALL mldnGetRuntimeInfo(MlDnRuntimeInfo* info);
MLDN_API const char* MLDN_CALL mldnGetLastError(void);
MLDN_API MlDnResult MLDN_CALL mldnCreateInstance(const MlDnInstanceCreateInfo* info, MlDnInstance* instance);
MLDN_API void MLDN_CALL mldnDestroyInstance(MlDnInstance instance);
MLDN_API MlDnResult MLDN_CALL mldnQueryDevice(MlDnInstance instance, const void* device, MlDnDeviceInfo* info);
MLDN_API MlDnResult MLDN_CALL mldnEnumerateModels(MlDnInstance instance, const void* device, uint32_t* count, MlDnModelInfo* models);
MLDN_API MlDnResult MLDN_CALL mldnCreateContext(MlDnInstance instance, const MlDnContextCreateInfo* info, MlDnContext* context, MlDnNegotiation* negotiation);
MLDN_API void MLDN_CALL mldnDestroyContext(MlDnContext context);
MLDN_API MlDnResult MLDN_CALL mldnGetNegotiation(MlDnContext context, MlDnNegotiation* negotiation);
MLDN_API MlDnResult MLDN_CALL mldnSetModel(MlDnContext context, MlDnModelSelector model, MlDnNegotiation* negotiation);
MLDN_API MlDnResult MLDN_CALL mldnDispatch(MlDnContext context, const MlDnFrameDesc* frame, MlDnDispatchResult* result);
MLDN_API void MLDN_CALL mldnResetHistory(MlDnContext context);
MLDN_API MlDnResult MLDN_CALL mldnEnumerateSettings(MlDnContext context, uint32_t* count, MlDnSettingInfo* settings);
MLDN_API MlDnResult MLDN_CALL mldnGetSetting(MlDnContext context, const char* key, double* value);
MLDN_API MlDnResult MLDN_CALL mldnSetSetting(MlDnContext context, const char* key, double value);
MLDN_API void MLDN_CALL mldnResetSettings(MlDnContext context);
MLDN_API MlDnResult MLDN_CALL mldnGetMemoryUsage(MlDnContext context, uint64_t* bytes);
MLDN_API MlDnResult MLDN_CALL mldnGetProfileStages(MlDnContext context, uint32_t* count, const char** names);
#endif

// Setting keys (sdk.* and the families'); mldnEnumerateSettings lists them with types, ranges and defaults.
#define MLDN_SETTING_SDK_UPSCALER_HINT "sdk.upscaler.hint"
#define MLDN_SETTING_SDK_UPSCALER_SHARPNESS "sdk.upscaler.sharpness"
#define MLDN_SETTING_V7_DETAIL_MODE "v7.detail.mode"
#define MLDN_SETTING_V7_DETAIL_RAW_ALLOWANCE "v7.detail.raw_allowance"
#define MLDN_SETTING_V7_DETAIL_STEADIER_ERROR "v7.detail.steadier_error"
#define MLDN_SETTING_V7_DETAIL_MOTION_FADE "v7.detail.motion_fade"
#define MLDN_SETTING_V7_DETAIL_GRAIN_BAND_LO "v7.detail.grain_band_lo"
#define MLDN_SETTING_V7_DETAIL_GRAIN_BAND_HI "v7.detail.grain_band_hi"
#define MLDN_SETTING_V7_DETAIL_KEEP_SHARP "v7.detail.keep_sharp"
#define MLDN_SETTING_V7_CLEAN_KEEP "v7.clean.keep"
#define MLDN_SETTING_V7_CLEAN_CONFIRM_FRAMES "v7.clean.confirm_frames"
#define MLDN_SETTING_V7_CLEAN_MAX_NOISE "v7.clean.max_noise"
#define MLDN_SETTING_V7_DISPLAY_STILL_FRAMES "v7.display.still_frames"
#define MLDN_SETTING_V7_SHADING_NORMAL_DETAIL "v7.shading.normal_detail"
#define MLDN_SETTING_V7_DETAIL_BLEND "v7.detail.blend"
#define MLDN_SETTING_V7_SKIN_STEADY "v7.skin.steady"
#define MLDN_SETTING_V10_SHADING_NORMAL_DETAIL "v10.shading.normal_detail"
#define MLDN_SETTING_V10_PERF_TRIM_POOLING "v10.perf.trim_pooling"
#define MLDN_SETTING_V10_SKIN_STEADY "v10.skin.steady"
#define MLDN_SETTING_V10_EDGES_CALM "v10.edges.calm"

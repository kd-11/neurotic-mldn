// MLDN SDK (nr_mldn.dll): the ML ray-tracing denoiser as a versioned C ABI library.
//
// Call sequence:
//   mldnGetRuntimeInfo            -> the DLL release and the contract range it serves (no instance needed)
//   mldnCreateInstance            -> contractVersion = MLDN_CONTRACT_VERSION
//   (Vulkan, before the game creates its device: mldnVkGetDeviceRequirements)
//   mldnQueryDevice / mldnEnumerateModels -> the embedded model versions and a verdict for this client and device
//   mldnCreateContext             -> declare the inputs you will send; the negotiation says what is used / derived
//   per frame: mldnDispatch       -> denoise + upscale into the display-resolution output
//   mldnEnumerateSettings / mldnSetSetting -> every user, tuning and debug knob, versioned
//
// ABI rules: C only; every extensible struct starts with sType / size / pNext and only grows at the end (the DLL reads
// the fields `size` covers); arrays of extensible structs are strided by the first element's size; unknown sTypes in a
// chain are skipped and reported. The contract (enums, structs, functions, inputs, settings) is in
// nr_mldn_contract.h. Backend structs: nr_mldn_d3d12.h, nr_mldn_vulkan.h.
#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#define MLDN_CALL __cdecl
#if defined(MLDN_BUILD_DLL)
#define MLDN_API __declspec(dllexport)
#else
#define MLDN_API __declspec(dllimport)
#endif
#else
#define MLDN_CALL
#define MLDN_API __attribute__((visibility("default")))
#endif

#define MLDN_MAKE_VERSION(major, minor, patch) \
    ((((uint32_t)(major)) << 22) | (((uint32_t)(minor)) << 12) | ((uint32_t)(patch)))
#define MLDN_VERSION_MAJOR(v) ((uint32_t)(v) >> 22)
#define MLDN_VERSION_MINOR(v) (((uint32_t)(v) >> 12) & 0x3FFu)
#define MLDN_VERSION_PATCH(v) ((uint32_t)(v) & 0xFFFu)

// Struct layouts are asserted for 64-bit targets (the generator computes the x64 offsets).
#if !defined(MLDN_LAYOUT_ASSERTS)
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
#define MLDN_LAYOUT_ASSERTS 1
#else
#define MLDN_LAYOUT_ASSERTS 0
#endif
#endif
#if defined(__cplusplus)
#define MLDN_STATIC_ASSERT(cond, name) static_assert(cond, #name)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define MLDN_STATIC_ASSERT(cond, name) _Static_assert(cond, #name)
#else
#define MLDN_STATIC_ASSERT(cond, name) typedef char mldn_assert_##name[(cond) ? 1 : -1]
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MlDnInstance_T* MlDnInstance;
typedef struct MlDnContext_T* MlDnContext;

// The first three fields of every extensible struct, for walking pNext chains.
typedef struct MlDnStructHeader
{
    uint32_t sType;
    uint32_t size;
    const void* pNext;
} MlDnStructHeader;

// level: MlDnLogLevel. message: UTF-8, valid for the call only.
typedef void(MLDN_CALL* PFN_mldnLogCallback)(void* userData, uint32_t level, const char* message);

#include "nr_mldn_contract.h"

// Initialises an extensible struct: MLDN_INIT(MlDnInstanceCreateInfo, MLDN_STYPE_INSTANCE_CREATE_INFO, info);
#define MLDN_INIT(type, stype, var)       \
    type var;                             \
    memset(&var, 0, sizeof(var));         \
    var.sType = (uint32_t)(stype);        \
    var.size = (uint32_t)sizeof(type)

#ifdef __cplusplus
}
#endif

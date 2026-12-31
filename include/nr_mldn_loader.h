// Generated from the MLDN SDK contract -- do not edit.
// MLDN SDK: header-only dynamic loader (Windows). Loads nr_mldn.dll, resolves every entry point and checks that
// the DLL serves this header's contract version. For games that load the SDK at run time instead of linking
// nr_mldn.lib (plug-ins, optional features).
//
//     MlDnLoader mldn;
//     if (mldnLoaderOpen(&mldn, NULL) == MLDN_SUCCESS)   // NULL: MLDN_DLL_NAME on the default search path
//         mldn.CreateInstance(&info, &instance);
#pragma once

#ifdef _WIN32
#define MLDN_LOADER_H 1
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <string.h>

#ifndef MLDN_NO_PROTOTYPES
#define MLDN_NO_PROTOTYPES
#endif
#include "nr_mldn.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MlDnLoader
{
    HMODULE module;
    MlDnRuntimeInfo runtime;   // filled by mldnLoaderOpen
    PFN_mldnGetRuntimeInfo GetRuntimeInfo;
    PFN_mldnGetLastError GetLastError;
    PFN_mldnCreateInstance CreateInstance;
    PFN_mldnDestroyInstance DestroyInstance;
    PFN_mldnQueryDevice QueryDevice;
    PFN_mldnEnumerateModels EnumerateModels;
    PFN_mldnCreateContext CreateContext;
    PFN_mldnDestroyContext DestroyContext;
    PFN_mldnGetNegotiation GetNegotiation;
    PFN_mldnSetModel SetModel;
    PFN_mldnDispatch Dispatch;
    PFN_mldnResetHistory ResetHistory;
    PFN_mldnEnumerateSettings EnumerateSettings;
    PFN_mldnGetSetting GetSetting;
    PFN_mldnSetSetting SetSetting;
    PFN_mldnResetSettings ResetSettings;
    PFN_mldnGetMemoryUsage GetMemoryUsage;
    PFN_mldnGetProfileStages GetProfileStages;
    void* VkGetDeviceRequirements;   // PFN_mldnVkGetDeviceRequirements (vulkan header)
} MlDnLoader;

static inline void mldnLoaderClose(MlDnLoader* loader)
{
    if (loader->module)
        FreeLibrary(loader->module);
    memset(loader, 0, sizeof(*loader));
}

// path: NULL = MLDN_DLL_NAME. MLDN_ERROR_NOT_FOUND: no DLL or a missing entry point;
// MLDN_ERROR_INCOMPATIBLE_VERSION: the DLL doesn't serve MLDN_CONTRACT_VERSION.
static inline MlDnResult mldnLoaderOpen(MlDnLoader* loader, const wchar_t* path)
{
    memset(loader, 0, sizeof(*loader));
    loader->module = LoadLibraryW(path ? path : L"" MLDN_DLL_NAME);
    if (!loader->module)
        return MLDN_ERROR_NOT_FOUND;
    *(void**)&loader->GetRuntimeInfo = (void*)GetProcAddress(loader->module, "mldnGetRuntimeInfo");
    if (!loader->GetRuntimeInfo) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->GetLastError = (void*)GetProcAddress(loader->module, "mldnGetLastError");
    if (!loader->GetLastError) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->CreateInstance = (void*)GetProcAddress(loader->module, "mldnCreateInstance");
    if (!loader->CreateInstance) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->DestroyInstance = (void*)GetProcAddress(loader->module, "mldnDestroyInstance");
    if (!loader->DestroyInstance) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->QueryDevice = (void*)GetProcAddress(loader->module, "mldnQueryDevice");
    if (!loader->QueryDevice) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->EnumerateModels = (void*)GetProcAddress(loader->module, "mldnEnumerateModels");
    if (!loader->EnumerateModels) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->CreateContext = (void*)GetProcAddress(loader->module, "mldnCreateContext");
    if (!loader->CreateContext) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->DestroyContext = (void*)GetProcAddress(loader->module, "mldnDestroyContext");
    if (!loader->DestroyContext) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->GetNegotiation = (void*)GetProcAddress(loader->module, "mldnGetNegotiation");
    if (!loader->GetNegotiation) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->SetModel = (void*)GetProcAddress(loader->module, "mldnSetModel");
    if (!loader->SetModel) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->Dispatch = (void*)GetProcAddress(loader->module, "mldnDispatch");
    if (!loader->Dispatch) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->ResetHistory = (void*)GetProcAddress(loader->module, "mldnResetHistory");
    if (!loader->ResetHistory) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->EnumerateSettings = (void*)GetProcAddress(loader->module, "mldnEnumerateSettings");
    if (!loader->EnumerateSettings) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->GetSetting = (void*)GetProcAddress(loader->module, "mldnGetSetting");
    if (!loader->GetSetting) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->SetSetting = (void*)GetProcAddress(loader->module, "mldnSetSetting");
    if (!loader->SetSetting) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->ResetSettings = (void*)GetProcAddress(loader->module, "mldnResetSettings");
    if (!loader->ResetSettings) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->GetMemoryUsage = (void*)GetProcAddress(loader->module, "mldnGetMemoryUsage");
    if (!loader->GetMemoryUsage) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    *(void**)&loader->GetProfileStages = (void*)GetProcAddress(loader->module, "mldnGetProfileStages");
    if (!loader->GetProfileStages) { mldnLoaderClose(loader); return MLDN_ERROR_NOT_FOUND; }
    loader->VkGetDeviceRequirements = (void*)GetProcAddress(loader->module, "mldnVkGetDeviceRequirements");
    memset(&loader->runtime, 0, sizeof(loader->runtime));
    loader->runtime.sType = MLDN_STYPE_RUNTIME_INFO;
    loader->runtime.size = (uint32_t)sizeof(loader->runtime);
    if (loader->GetRuntimeInfo(&loader->runtime) != MLDN_SUCCESS ||
        MLDN_VERSION_MAJOR(loader->runtime.contractVersion) != MLDN_VERSION_MAJOR(MLDN_CONTRACT_VERSION) ||
        loader->runtime.contractVersion < MLDN_CONTRACT_VERSION ||
        loader->runtime.minContractVersion > MLDN_CONTRACT_VERSION)
    {
        mldnLoaderClose(loader);
        return MLDN_ERROR_INCOMPATIBLE_VERSION;
    }
    return MLDN_SUCCESS;
}

#ifdef __cplusplus
}
#endif
#endif  // _WIN32

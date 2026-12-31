// Generated from the MLDN SDK contract -- do not edit.
// MLDN SDK: the D3D12 backend structs (contract 0.1.0).
#pragma once

#include <d3d12.h>

#include "nr_mldn.h"

#ifdef __cplusplus
extern "C" {
#endif

// (since 0.0.1)
typedef struct MlDnD3D12Device
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    ID3D12Device* device;
} MlDnD3D12Device;

// (since 0.0.1)
typedef struct MlDnD3D12Resource
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    ID3D12Resource* resource;
    D3D12_RESOURCE_STATES state;  // Current state; the SDK leaves it in this state.
    DXGI_FORMAT viewFormat;  // Required for typeless resources; DXGI_FORMAT_UNKNOWN = the resource's format.
} MlDnD3D12Resource;

// (since 0.0.1)
typedef struct MlDnD3D12CommandList
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    ID3D12GraphicsCommandList* commandList;
} MlDnD3D12CommandList;

// Chain on MlDnFrameDesc: timestamps before the first stage and after each stage (mldnGetProfileStages names them).
// (since 0.0.1)
typedef struct MlDnD3D12Profiler
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    ID3D12QueryHeap* queryHeap;
    uint32_t capacity;
} MlDnD3D12Profiler;

#if MLDN_LAYOUT_ASSERTS
MLDN_STATIC_ASSERT(sizeof(MlDnD3D12Device) == 24, MlDnD3D12Device_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Device, sType) == 0, MlDnD3D12Device_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Device, size) == 4, MlDnD3D12Device_size);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Device, pNext) == 8, MlDnD3D12Device_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Device, device) == 16, MlDnD3D12Device_device);
MLDN_STATIC_ASSERT(sizeof(MlDnD3D12Resource) == 32, MlDnD3D12Resource_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, sType) == 0, MlDnD3D12Resource_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, size) == 4, MlDnD3D12Resource_size);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, pNext) == 8, MlDnD3D12Resource_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, resource) == 16, MlDnD3D12Resource_resource);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, state) == 24, MlDnD3D12Resource_state);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Resource, viewFormat) == 28, MlDnD3D12Resource_viewFormat);
MLDN_STATIC_ASSERT(sizeof(MlDnD3D12CommandList) == 24, MlDnD3D12CommandList_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12CommandList, sType) == 0, MlDnD3D12CommandList_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12CommandList, size) == 4, MlDnD3D12CommandList_size);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12CommandList, pNext) == 8, MlDnD3D12CommandList_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12CommandList, commandList) == 16, MlDnD3D12CommandList_commandList);
MLDN_STATIC_ASSERT(sizeof(MlDnD3D12Profiler) == 32, MlDnD3D12Profiler_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Profiler, sType) == 0, MlDnD3D12Profiler_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Profiler, size) == 4, MlDnD3D12Profiler_size);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Profiler, pNext) == 8, MlDnD3D12Profiler_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Profiler, queryHeap) == 16, MlDnD3D12Profiler_queryHeap);
MLDN_STATIC_ASSERT(offsetof(MlDnD3D12Profiler, capacity) == 24, MlDnD3D12Profiler_capacity);
#endif


#ifndef MLDN_NO_PROTOTYPES
#endif

#ifdef __cplusplus
}
#endif

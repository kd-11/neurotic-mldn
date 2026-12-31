// Generated from the MLDN SDK contract -- do not edit.
// MLDN SDK: the Vulkan backend structs (contract 0.1.0).
#pragma once

#ifndef MLDN_NO_VULKAN_INCLUDE
#include <vulkan/vulkan.h>
#endif

#include "nr_mldn.h"

#ifdef __cplusplus
extern "C" {
#endif

// (since 0.0.1)
typedef struct MlDnVkDevice
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    VkInstance instance;
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    uint32_t queueFamilyIndex;
    uint32_t apiVersion;
    PFN_vkGetInstanceProcAddr getInstanceProcAddr;
    uint32_t enabledExtensionCount;
    const char* const* enabledExtensions;
    const void* enabledFeatures;  // The VkPhysicalDeviceFeatures2 chain the device was created with.
} MlDnVkDevice;

// Inputs need VK_IMAGE_USAGE_TRANSFER_SRC_BIT and a client output VK_IMAGE_USAGE_TRANSFER_DST_BIT; the SDK copies at
// the subresource range's base mip and layer. (since 0.0.1)
typedef struct MlDnVkImage
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    VkImage image;
    VkFormat format;
    VkImageSubresourceRange subresourceRange;
    VkImageLayout layout;  // Current layout; restored after the dispatch.
    VkPipelineStageFlags2 stageMask;  // The last stages that touched the image (0 = all); the SDK's copy waits for them, and they see the image again after it.
    VkAccessFlags2 accessMask;  // Their accesses.
    uint32_t queueFamilyIndex;
    VkExtent2D extent;  // Its size at the base mip; FSR describes the images it reads by it (a VkImage can't be asked). 0 x 0 = the render size (an exposure texture: 1 x 1).
} MlDnVkImage;

// (since 0.0.1)
typedef struct MlDnVkCommandBuffer
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    VkCommandBuffer commandBuffer;  // Recording, outside a render pass.
} MlDnVkCommandBuffer;

// Filled before the game creates its device. Arrays are instance-owned. (since 0.0.1)
typedef struct MlDnVkDeviceRequirements
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    uint32_t minApiVersion;
    uint32_t requiredExtensionCount;
    const char* const* requiredExtensions;
    uint32_t optionalExtensionCount;
    const char* const* optionalExtensions;  // Enable each one the device supports (FidelityFX calls their entry points wherever the GPU has them).
    const void* requiredFeatures;  // A VkPhysicalDeviceFeatures2 chain to merge into the device's.
} MlDnVkDeviceRequirements;

// Chain on MlDnFrameDesc: timestamps before the first stage and after each stage (mldnGetProfileStages names them),
// into a VK_QUERY_TYPE_TIMESTAMP pool the client resets before the dispatch. (since 0.0.1)
typedef struct MlDnVkProfiler
{
    uint32_t sType;
    uint32_t size;  // sizeof as the caller compiled it.
    const void* pNext;
    VkQueryPool queryPool;
    uint32_t capacity;  // Queries from 0 the SDK may write.
} MlDnVkProfiler;

#if MLDN_LAYOUT_ASSERTS
MLDN_STATIC_ASSERT(sizeof(MlDnVkDevice) == 80, MlDnVkDevice_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, sType) == 0, MlDnVkDevice_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, size) == 4, MlDnVkDevice_size);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, pNext) == 8, MlDnVkDevice_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, instance) == 16, MlDnVkDevice_instance);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, physicalDevice) == 24, MlDnVkDevice_physicalDevice);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, device) == 32, MlDnVkDevice_device);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, queueFamilyIndex) == 40, MlDnVkDevice_queueFamilyIndex);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, apiVersion) == 44, MlDnVkDevice_apiVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, getInstanceProcAddr) == 48, MlDnVkDevice_getInstanceProcAddr);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, enabledExtensionCount) == 56, MlDnVkDevice_enabledExtensionCount);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, enabledExtensions) == 64, MlDnVkDevice_enabledExtensions);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDevice, enabledFeatures) == 72, MlDnVkDevice_enabledFeatures);
MLDN_STATIC_ASSERT(sizeof(MlDnVkImage) == 88, MlDnVkImage_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, sType) == 0, MlDnVkImage_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, size) == 4, MlDnVkImage_size);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, pNext) == 8, MlDnVkImage_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, image) == 16, MlDnVkImage_image);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, format) == 24, MlDnVkImage_format);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, subresourceRange) == 28, MlDnVkImage_subresourceRange);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, layout) == 48, MlDnVkImage_layout);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, stageMask) == 56, MlDnVkImage_stageMask);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, accessMask) == 64, MlDnVkImage_accessMask);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, queueFamilyIndex) == 72, MlDnVkImage_queueFamilyIndex);
MLDN_STATIC_ASSERT(offsetof(MlDnVkImage, extent) == 76, MlDnVkImage_extent);
MLDN_STATIC_ASSERT(sizeof(MlDnVkCommandBuffer) == 24, MlDnVkCommandBuffer_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnVkCommandBuffer, sType) == 0, MlDnVkCommandBuffer_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnVkCommandBuffer, size) == 4, MlDnVkCommandBuffer_size);
MLDN_STATIC_ASSERT(offsetof(MlDnVkCommandBuffer, pNext) == 8, MlDnVkCommandBuffer_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnVkCommandBuffer, commandBuffer) == 16, MlDnVkCommandBuffer_commandBuffer);
MLDN_STATIC_ASSERT(sizeof(MlDnVkDeviceRequirements) == 56, MlDnVkDeviceRequirements_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, sType) == 0, MlDnVkDeviceRequirements_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, size) == 4, MlDnVkDeviceRequirements_size);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, pNext) == 8, MlDnVkDeviceRequirements_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, minApiVersion) == 16, MlDnVkDeviceRequirements_minApiVersion);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, requiredExtensionCount) == 20, MlDnVkDeviceRequirements_requiredExtensionCount);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, requiredExtensions) == 24, MlDnVkDeviceRequirements_requiredExtensions);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, optionalExtensionCount) == 32, MlDnVkDeviceRequirements_optionalExtensionCount);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, optionalExtensions) == 40, MlDnVkDeviceRequirements_optionalExtensions);
MLDN_STATIC_ASSERT(offsetof(MlDnVkDeviceRequirements, requiredFeatures) == 48, MlDnVkDeviceRequirements_requiredFeatures);
MLDN_STATIC_ASSERT(sizeof(MlDnVkProfiler) == 32, MlDnVkProfiler_sizeof);
MLDN_STATIC_ASSERT(offsetof(MlDnVkProfiler, sType) == 0, MlDnVkProfiler_sType);
MLDN_STATIC_ASSERT(offsetof(MlDnVkProfiler, size) == 4, MlDnVkProfiler_size);
MLDN_STATIC_ASSERT(offsetof(MlDnVkProfiler, pNext) == 8, MlDnVkProfiler_pNext);
MLDN_STATIC_ASSERT(offsetof(MlDnVkProfiler, queryPool) == 16, MlDnVkProfiler_queryPool);
MLDN_STATIC_ASSERT(offsetof(MlDnVkProfiler, capacity) == 24, MlDnVkProfiler_capacity);
#endif

// Before the game creates its VkDevice: the API version, device extensions and features to enable, FSR's included
// (FidelityFX picks its shaders by what the GPU supports: subgroup size control, 16-bit arithmetic, and FSR 4's 8-bit
// integer dot products, compute derivatives and partially bound descriptors, each where the GPU has it). The feature
// chain is instance-owned and valid until the next call. (since 0.0.1)
typedef MlDnResult(MLDN_CALL* PFN_mldnVkGetDeviceRequirements)(MlDnInstance instance, VkPhysicalDevice physicalDevice, MlDnVkDeviceRequirements* requirements);

#ifndef MLDN_NO_PROTOTYPES
MLDN_API MlDnResult MLDN_CALL mldnVkGetDeviceRequirements(MlDnInstance instance, VkPhysicalDevice physicalDevice, MlDnVkDeviceRequirements* requirements);
#endif

#ifdef __cplusplus
}
#endif

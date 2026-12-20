#pragma once

#ifndef RIS_KTX2_NO_VULKAN

/**
 * @file Vulkan.hpp
 * @brief C++ API for uploading Ktx2Texture instances to Vulkan via libktx.
 */

#include "Ktx2Texture.hpp"
#include <ktxvulkan.h>
#include "KtxErrorCode.hpp"

namespace ris_ktx2
{

/**
 * @brief Allocate and initialize a ktxVulkanDeviceInfo using explicit Vulkan function pointers.
 * @return Newly allocated ktxVulkanDeviceInfo*, or nullptr on failure.
 */
API_EXPORT ktxVulkanDeviceInfo* createVulkanDeviceInfoEx(
    VkInstance instance,
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkQueue queue,
    VkCommandPool cmdPool,
    const VkAllocationCallbacks* pAllocator,
    const ktxVulkanFunctions* pFunctions);

/**
 * @brief Allocate and initialize a ktxVulkanDeviceInfo using default Vulkan symbol resolution.
 * @return Newly allocated ktxVulkanDeviceInfo*, or nullptr on failure.
 */
API_EXPORT ktxVulkanDeviceInfo* createVulkanDeviceInfo(
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkQueue queue,
    VkCommandPool cmdPool,
    const VkAllocationCallbacks* pAllocator);

/**
 * @brief Initialize an existing ktxVulkanDeviceInfo using explicit Vulkan function pointers.
 * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if required handles are null, or another KtxErrorCode.
 */
API_EXPORT KtxErrorCode constructVulkanDeviceInfoEx(
    ktxVulkanDeviceInfo* vdi,
    VkInstance instance,
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkQueue queue,
    VkCommandPool cmdPool,
    const VkAllocationCallbacks* pAllocator,
    const ktxVulkanFunctions* pFunctions);

/**
 * @brief Initialize an existing ktxVulkanDeviceInfo using default Vulkan symbol resolution.
 * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if required handles are null, or another KtxErrorCode.
 */
API_EXPORT KtxErrorCode constructVulkanDeviceInfo(
    ktxVulkanDeviceInfo* vdi,
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkQueue queue,
    VkCommandPool cmdPool,
    const VkAllocationCallbacks* pAllocator);

/**
 * @brief Release resources inside a ktxVulkanDeviceInfo initialized with constructVulkanDeviceInfo[Ex]().
 * @param vdi Pointer to device info, or nullptr (no-op).
 */
API_EXPORT void destructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi);

/**
 * @brief Destroy and free a ktxVulkanDeviceInfo created with createVulkanDeviceInfo[Ex]().
 * @param vdi Pointer to device info, or nullptr (no-op).
 */
API_EXPORT void destroyVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi);

/**
 * @brief Upload a Ktx2Texture to Vulkan with optimal tiling and shader-read-only layout.
 * @param texture Source texture to upload.
 * @param vdi Initialized Vulkan device info.
 * @param vkTexture Receives the uploaded Vulkan image and memory handles.
 * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
 */
API_EXPORT KtxErrorCode vkUpload(
    Ktx2Texture& texture,
    ktxVulkanDeviceInfo* vdi,
    ktxVulkanTexture* vkTexture);

/**
 * @brief Upload a Ktx2Texture to Vulkan with explicit tiling, usage flags, and final image layout.
 * @param texture Source texture to upload.
 * @param vdi Initialized Vulkan device info.
 * @param vkTexture Receives the uploaded Vulkan image and memory handles.
 * @param tiling Desired VkImageTiling.
 * @param usageFlags Desired VkImageUsageFlags.
 * @param finalLayout Desired final VkImageLayout.
 * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
 */
API_EXPORT KtxErrorCode vkUploadEx(
    Ktx2Texture& texture,
    ktxVulkanDeviceInfo* vdi,
    ktxVulkanTexture* vkTexture,
    VkImageTiling tiling,
    VkImageUsageFlags usageFlags,
    VkImageLayout finalLayout);

/**
 * @brief Destroy the VkImage and free the VkDeviceMemory of an uploaded ktxVulkanTexture.
 * @param vkTexture Uploaded texture to destroy, or nullptr (no-op).
 * @param device Vulkan device that owns the image, or VK_NULL_HANDLE (no-op).
 * @param pAllocator Allocation callbacks used during upload, or nullptr.
 */
API_EXPORT void destructVulkanTexture(
    ktxVulkanTexture* vkTexture,
    VkDevice device,
    const VkAllocationCallbacks* pAllocator);

} // namespace ris_ktx2

#endif // RIS_KTX2_NO_VULKAN

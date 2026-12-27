#pragma once

#ifndef RIS_KTX2_NO_VULKAN

/**
 * @file vulkan.hpp
 * @brief C++ API for uploading Ktx2Texture instances to Vulkan via libktx.
 */

#include <vulkan/vulkan.h>
#include <ktxvulkan.h>

#include "ktx2_texture.hpp"
#include "ktx_error_code.hpp"

namespace ris_ktx2 {

/**
 * @brief Allocate and initialize a ktxVulkanDeviceInfo using explicit Vulkan function pointers.
 * @return Newly allocated ktxVulkanDeviceInfo*, or nullptr on failure.
 */
API_EXPORT ktxVulkanDeviceInfo* CreateVulkanDeviceInfoEx(
    VkInstance instance, VkPhysicalDevice physical_device, VkDevice device, VkQueue queue,
    VkCommandPool cmd_pool, const VkAllocationCallbacks* allocator,
    const ktxVulkanFunctions* functions);

/**
 * @brief Allocate and initialize a ktxVulkanDeviceInfo using default Vulkan symbol resolution.
 * @return Newly allocated ktxVulkanDeviceInfo*, or nullptr on failure.
 */
API_EXPORT ktxVulkanDeviceInfo* CreateVulkanDeviceInfo(
    VkPhysicalDevice physical_device, VkDevice device, VkQueue queue, VkCommandPool cmd_pool,
    const VkAllocationCallbacks* allocator);

/**
 * @brief Initialize an existing ktxVulkanDeviceInfo using explicit Vulkan function pointers.
 * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if required handles are null, or another KtxErrorCode.
 */
API_EXPORT KtxErrorCode ConstructVulkanDeviceInfoEx(
    ktxVulkanDeviceInfo* vdi, VkInstance instance, VkPhysicalDevice physical_device,
    VkDevice device, VkQueue queue, VkCommandPool cmd_pool,
    const VkAllocationCallbacks* allocator, const ktxVulkanFunctions* functions);

/**
 * @brief Initialize an existing ktxVulkanDeviceInfo using default Vulkan symbol resolution.
 * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if required handles are null, or another KtxErrorCode.
 */
API_EXPORT KtxErrorCode ConstructVulkanDeviceInfo(
    ktxVulkanDeviceInfo* vdi, VkPhysicalDevice physical_device, VkDevice device, VkQueue queue,
    VkCommandPool cmd_pool, const VkAllocationCallbacks* allocator);

/**
 * @brief Release resources inside a ktxVulkanDeviceInfo initialized with ConstructVulkanDeviceInfo[Ex]().
 * @param vdi Pointer to device info, or nullptr (no-op).
 */
API_EXPORT void DestructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi);

/**
 * @brief Destroy and free a ktxVulkanDeviceInfo created with CreateVulkanDeviceInfo[Ex]().
 * @param vdi Pointer to device info, or nullptr (no-op).
 */
API_EXPORT void DestroyVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi);

/**
 * @brief Upload a Ktx2Texture to Vulkan with optimal tiling and shader-read-only layout.
 * @param texture Source texture to upload.
 * @param vdi Initialized Vulkan device info.
 * @param vk_texture Receives the uploaded Vulkan image and memory handles.
 * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
 */
API_EXPORT KtxErrorCode VkUpload(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi,
                                 ktxVulkanTexture* vk_texture);

/**
 * @brief Upload a Ktx2Texture to Vulkan with explicit tiling, usage flags, and final image layout.
 * @param texture Source texture to upload.
 * @param vdi Initialized Vulkan device info.
 * @param vk_texture Receives the uploaded Vulkan image and memory handles.
 * @param tiling Desired VkImageTiling.
 * @param usage_flags Desired VkImageUsageFlags.
 * @param final_layout Desired final VkImageLayout.
 * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
 */
API_EXPORT KtxErrorCode VkUploadEx(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi,
                                   ktxVulkanTexture* vk_texture, VkImageTiling tiling,
                                   VkImageUsageFlags usage_flags, VkImageLayout final_layout);

/**
 * @brief Destroy the VkImage and free the VkDeviceMemory of an uploaded ktxVulkanTexture.
 * @param vk_texture Uploaded texture to destroy, or nullptr (no-op).
 * @param device Vulkan device that owns the image, or VK_NULL_HANDLE (no-op).
 * @param allocator Allocation callbacks used during upload, or nullptr.
 */
API_EXPORT void DestructVulkanTexture(ktxVulkanTexture* vk_texture, VkDevice device,
                                      const VkAllocationCallbacks* allocator);

}  // namespace ris_ktx2

#endif  // RIS_KTX2_NO_VULKAN

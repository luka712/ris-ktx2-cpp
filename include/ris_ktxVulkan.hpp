#pragma once

/**
 * @file ris_ktxVulkan.hpp
 * @brief Vulkan upload of KTX2 textures: thin wrappers around libktx's Vulkan loader (ktxvulkan.h).
 *
 * ris_ktx2 does not link against the Vulkan loader. Pass your vkGetInstanceProcAddr in
 * ktxVulkanFunctions::vkGetInstanceProcAddr (other members may stay null) together with your VkInstance to
 * ris_ktxVulkanDeviceInfo_CreateEx() or ris_ktxVulkanDeviceInfo_ConstructEx(), and libktx resolves every
 * other Vulkan function through it, the same way ris_ktxLoadOpenGL() works for OpenGL. The non-Ex variants
 * look the loader up in the already loaded process modules instead (libktx's dlopen(NULL) / GetModuleHandle),
 * which only works when the Vulkan loader is linked into, or globally loaded by, the process.
 *
 * All structs are libktx's own (ktxVulkanFunctions, ktxVulkanDeviceInfo, ktxVulkanTexture) and are blittable.
 *
 * @note AI-generated documentation.
 */

#include "ktx.h"
#include "macros.hpp"
#include <stdint.h>
#include <vulkan/vulkan.h>
#include <ktxvulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Allocate and construct a ktxVulkanDeviceInfo, resolving the Vulkan functions through @p pFunctions.
 *
 * Wraps ktxVulkanDeviceInfo_CreateEx(). The device info holds the device, queue and command pool used by
 * ris_ktxTexture2_VkUpload() and must outlive the uploads made with it. Free it with ris_ktxVulkanDeviceInfo_Destroy().
 *
 * @param instance       The VkInstance. Required for function loading through @p pFunctions.
 * @param physicalDevice The physical device.
 * @param device         The logical device the images are created on.
 * @param queue          Queue the upload commands are submitted to (must support transfer and, for mipmap generation, graphics).
 * @param cmdPool        Command pool for @p queue's family, from which the upload command buffer is allocated.
 * @param pAllocator     Vulkan allocation callbacks, or null.
 * @param pFunctions     Functions to use; at least vkGetInstanceProcAddr must be set. May be null to fall back to
 *                       the process-loaded Vulkan loader (see the file comment).
 * @return The new device info, or null if a handle is null or construction failed.
 * @note AI-generated documentation.
 */
API_EXPORT
ktxVulkanDeviceInfo* ris_ktxVulkanDeviceInfo_CreateEx(
	VkInstance instance,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator,
	const ktxVulkanFunctions* pFunctions);

/**
 * @brief Allocate and construct a ktxVulkanDeviceInfo using the process-loaded Vulkan loader.
 *
 * Wraps ktxVulkanDeviceInfo_Create(). Prefer ris_ktxVulkanDeviceInfo_CreateEx() when the Vulkan loader is
 * loaded dynamically (SDL, volk, C#), as this variant cannot find it then.
 *
 * @param physicalDevice The physical device.
 * @param device         The logical device the images are created on.
 * @param queue          Queue the upload commands are submitted to.
 * @param cmdPool        Command pool for @p queue's family.
 * @param pAllocator     Vulkan allocation callbacks, or null.
 * @return The new device info, or null if a handle is null or construction failed.
 * @note AI-generated documentation.
 */
API_EXPORT
ktxVulkanDeviceInfo* ris_ktxVulkanDeviceInfo_Create(
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator);

/**
 * @brief Construct a caller-allocated ktxVulkanDeviceInfo, resolving the Vulkan functions through @p pFunctions.
 *
 * Wraps ktxVulkanDeviceInfo_ConstructEx(). Release it with ris_ktxVulkanDeviceInfo_Destruct().
 *
 * @param This           The device info to construct.
 * @param instance       The VkInstance.
 * @param physicalDevice The physical device.
 * @param device         The logical device.
 * @param queue          Queue the upload commands are submitted to.
 * @param cmdPool        Command pool for @p queue's family.
 * @param pAllocator     Vulkan allocation callbacks, or null.
 * @param pFunctions     Functions to use; at least vkGetInstanceProcAddr must be set. May be null (see the file comment).
 * @return KTX_SUCCESS, KTX_INVALID_VALUE if @p This or a handle is null, KTX_NOT_FOUND if a Vulkan function
 *         could not be resolved, KTX_LIBRARY_NOT_LINKED if @p pFunctions is null and no Vulkan loader is loaded,
 *         or KTX_OUT_OF_MEMORY if the command buffer could not be allocated.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxVulkanDeviceInfo_ConstructEx(
	ktxVulkanDeviceInfo* This,
	VkInstance instance,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator,
	const ktxVulkanFunctions* pFunctions);

/**
 * @brief Construct a caller-allocated ktxVulkanDeviceInfo using the process-loaded Vulkan loader.
 *
 * Wraps ktxVulkanDeviceInfo_Construct(). Release it with ris_ktxVulkanDeviceInfo_Destruct().
 *
 * @param This           The device info to construct.
 * @param physicalDevice The physical device.
 * @param device         The logical device.
 * @param queue          Queue the upload commands are submitted to.
 * @param cmdPool        Command pool for @p queue's family.
 * @param pAllocator     Vulkan allocation callbacks, or null.
 * @return KTX_SUCCESS, KTX_INVALID_VALUE if @p This or a handle is null, KTX_LIBRARY_NOT_LINKED if no Vulkan
 *         loader is loaded in the process, KTX_NOT_FOUND if a Vulkan function could not be resolved,
 *         or KTX_OUT_OF_MEMORY if the command buffer could not be allocated.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxVulkanDeviceInfo_Construct(
	ktxVulkanDeviceInfo* This,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator);

/**
 * @brief Release the command buffer held by a device info constructed with ris_ktxVulkanDeviceInfo_Construct[Ex]().
 *
 * Wraps ktxVulkanDeviceInfo_Destruct(). Does not free @p This. Does nothing if @p This is null.
 *
 * @param This The device info.
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_ktxVulkanDeviceInfo_Destruct(ktxVulkanDeviceInfo* This);

/**
 * @brief Destruct and free a device info created with ris_ktxVulkanDeviceInfo_Create[Ex]().
 *
 * Wraps ktxVulkanDeviceInfo_Destroy(). Does nothing if @p This is null.
 *
 * @param This The device info.
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_ktxVulkanDeviceInfo_Destroy(ktxVulkanDeviceInfo* This);

/**
 * @brief Create a Vulkan image from the texture and upload all of its images.
 *
 * Wraps ktxTexture2_VkUpload(): optimal tiling, VK_IMAGE_USAGE_SAMPLED_BIT and final layout
 * VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL. The call blocks until the upload finished. Does not transcode:
 * call ris_ktxTexture2_TranscodeBasis() first if ris_ktxTexture2_NeedsTranscoding() returns true. The image
 * view is up to the caller (use vkTexture->viewType, imageFormat, levelCount and layerCount).
 * Free the image with ris_ktxVulkanTexture_Destruct().
 *
 * @param tex       The texture.
 * @param vdi       Device info from ris_ktxVulkanDeviceInfo_Create[Ex]() or ris_ktxVulkanDeviceInfo_Construct[Ex]().
 * @param vkTexture Receives the image, its memory and its properties.
 * @return KTX_SUCCESS, KTX_INVALID_VALUE if an argument is null, KTX_INVALID_OPERATION if the format is not
 *         supported by the device, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_VkUpload(ktxTexture2* tex, ktxVulkanDeviceInfo* vdi, ktxVulkanTexture* vkTexture);

/**
 * @brief Create a Vulkan image from the texture with the given tiling, usage and final layout, and upload all of its images.
 *
 * Wraps ktxTexture2_VkUploadEx(). See ris_ktxTexture2_VkUpload().
 *
 * @param tex         The texture.
 * @param vdi         Device info.
 * @param vkTexture   Receives the image, its memory and its properties.
 * @param tiling      VK_IMAGE_TILING_OPTIMAL or VK_IMAGE_TILING_LINEAR.
 * @param usageFlags  Image usage; VK_IMAGE_USAGE_TRANSFER_DST_BIT (and TRANSFER_SRC_BIT for mipmap generation) is added by libktx.
 * @param finalLayout Layout the image is left in, e.g. VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL.
 * @return KTX_SUCCESS, KTX_INVALID_VALUE if an argument is null, KTX_INVALID_OPERATION if the format/tiling
 *         is not supported by the device, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_VkUploadEx(
	ktxTexture2* tex,
	ktxVulkanDeviceInfo* vdi,
	ktxVulkanTexture* vkTexture,
	VkImageTiling tiling,
	VkImageUsageFlags usageFlags,
	VkImageLayout finalLayout);

/**
 * @brief Destroy the image and free the memory of a texture uploaded with ris_ktxTexture2_VkUpload[Ex]().
 *
 * Wraps ktxVulkanTexture_Destruct(). Destroy image views and samplers that use the image first.
 * Does nothing if @p vkTexture or @p device is null.
 *
 * @param vkTexture  The uploaded texture.
 * @param device     The device the image was created on.
 * @param pAllocator The allocation callbacks used for the upload, or null.
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_ktxVulkanTexture_Destruct(ktxVulkanTexture* vkTexture, VkDevice device, const VkAllocationCallbacks* pAllocator);

#ifdef __cplusplus
}
#endif

// src/cpp/vulkan.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#include "ris-ktx2/vulkan.hpp"

#include "ris_ktxVulkan.hpp"

namespace ris_ktx2 {

ktxVulkanDeviceInfo* CreateVulkanDeviceInfoEx(VkInstance instance, VkPhysicalDevice physical_device,
                                              VkDevice device, VkQueue queue,
                                              VkCommandPool cmd_pool,
                                              const VkAllocationCallbacks* allocator,
                                              const ktxVulkanFunctions* functions) {
  return ris_ktxVulkanDeviceInfo_CreateEx(instance, physical_device, device, queue, cmd_pool,
                                          allocator, functions);
}

ktxVulkanDeviceInfo* CreateVulkanDeviceInfo(VkPhysicalDevice physical_device, VkDevice device,
                                            VkQueue queue, VkCommandPool cmd_pool,
                                            const VkAllocationCallbacks* allocator) {
  return ris_ktxVulkanDeviceInfo_Create(physical_device, device, queue, cmd_pool, allocator);
}

KtxErrorCode ConstructVulkanDeviceInfoEx(ktxVulkanDeviceInfo* vdi, VkInstance instance,
                                         VkPhysicalDevice physical_device, VkDevice device,
                                         VkQueue queue, VkCommandPool cmd_pool,
                                         const VkAllocationCallbacks* allocator,
                                         const ktxVulkanFunctions* functions) {
  return static_cast<KtxErrorCode>(ris_ktxVulkanDeviceInfo_ConstructEx(
      vdi, instance, physical_device, device, queue, cmd_pool, allocator, functions));
}

KtxErrorCode ConstructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi, VkPhysicalDevice physical_device,
                                       VkDevice device, VkQueue queue, VkCommandPool cmd_pool,
                                       const VkAllocationCallbacks* allocator) {
  return static_cast<KtxErrorCode>(ris_ktxVulkanDeviceInfo_Construct(
      vdi, physical_device, device, queue, cmd_pool, allocator));
}

void DestructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi) { ris_ktxVulkanDeviceInfo_Destruct(vdi); }

void DestroyVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi) { ris_ktxVulkanDeviceInfo_Destroy(vdi); }

KtxErrorCode VkUpload(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi,
                      ktxVulkanTexture* vk_texture) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_VkUpload(texture.texture_, vdi, vk_texture));
}

KtxErrorCode VkUploadEx(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi,
                        ktxVulkanTexture* vk_texture, VkImageTiling tiling,
                        VkImageUsageFlags usage_flags, VkImageLayout final_layout) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_VkUploadEx(
      texture.texture_, vdi, vk_texture, tiling, usage_flags, final_layout));
}

void DestructVulkanTexture(ktxVulkanTexture* vk_texture, VkDevice device,
                           const VkAllocationCallbacks* allocator) {
  ris_ktxVulkanTexture_Destruct(vk_texture, device, allocator);
}

}  // namespace ris_ktx2

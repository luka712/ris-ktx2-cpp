// src/cpp/Vulkan.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#include "ris-ktx2/Vulkan.hpp"
#include "ris_ktxVulkan.hpp"

namespace ris_ktx2
{

ktxVulkanDeviceInfo* createVulkanDeviceInfoEx(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue queue, VkCommandPool cmdPool, const VkAllocationCallbacks* pAllocator, const ktxVulkanFunctions* pFunctions)
{
	return ris_ktxVulkanDeviceInfo_CreateEx(instance, physicalDevice, device, queue, cmdPool, pAllocator, pFunctions);
}

ktxVulkanDeviceInfo* createVulkanDeviceInfo(VkPhysicalDevice physicalDevice, VkDevice device, VkQueue queue, VkCommandPool cmdPool, const VkAllocationCallbacks* pAllocator)
{
	return ris_ktxVulkanDeviceInfo_Create(physicalDevice, device, queue, cmdPool, pAllocator);
}

KtxErrorCode constructVulkanDeviceInfoEx(ktxVulkanDeviceInfo* vdi, VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue queue, VkCommandPool cmdPool, const VkAllocationCallbacks* pAllocator, const ktxVulkanFunctions* pFunctions)
{
	return static_cast<KtxErrorCode>(ris_ktxVulkanDeviceInfo_ConstructEx(vdi, instance, physicalDevice, device, queue, cmdPool, pAllocator, pFunctions));
}

KtxErrorCode constructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue queue, VkCommandPool cmdPool, const VkAllocationCallbacks* pAllocator)
{
	return static_cast<KtxErrorCode>(ris_ktxVulkanDeviceInfo_Construct(vdi, physicalDevice, device, queue, cmdPool, pAllocator));
}

void destructVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi)
{
	ris_ktxVulkanDeviceInfo_Destruct(vdi);
}

void destroyVulkanDeviceInfo(ktxVulkanDeviceInfo* vdi)
{
	ris_ktxVulkanDeviceInfo_Destroy(vdi);
}

KtxErrorCode vkUpload(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi, ktxVulkanTexture* vkTexture)
{
	return static_cast<KtxErrorCode>(ris_ktxTexture2_VkUpload(texture.m_texture, vdi, vkTexture));
}

KtxErrorCode vkUploadEx(Ktx2Texture& texture, ktxVulkanDeviceInfo* vdi, ktxVulkanTexture* vkTexture, VkImageTiling tiling, VkImageUsageFlags usageFlags, VkImageLayout finalLayout)
{
	return static_cast<KtxErrorCode>(ris_ktxTexture2_VkUploadEx(texture.m_texture, vdi, vkTexture, tiling, usageFlags, finalLayout));
}

void destructVulkanTexture(ktxVulkanTexture* vkTexture, VkDevice device, const VkAllocationCallbacks* pAllocator)
{
	ris_ktxVulkanTexture_Destruct(vkTexture, device, pAllocator);
}

} // namespace ris_ktx2

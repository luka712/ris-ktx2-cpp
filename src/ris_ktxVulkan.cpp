// src/ris_ktxVulkan.cpp

#include "ris_ktxVulkan.hpp"
#include "ris_ktx_logging.hpp"
#include <spdlog/spdlog.h>

API_EXPORT ktxVulkanDeviceInfo* ris_ktxVulkanDeviceInfo_CreateEx(
	VkInstance instance,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator,
	const ktxVulkanFunctions* pFunctions)
{
	if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE || queue == VK_NULL_HANDLE || cmdPool == VK_NULL_HANDLE)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxVulkanDeviceInfo_CreateEx: physicalDevice, device, queue or cmdPool is null");
		return nullptr;
	}
	return ktxVulkanDeviceInfo_CreateEx(instance, physicalDevice, device, queue, cmdPool, pAllocator, pFunctions);
}

API_EXPORT ktxVulkanDeviceInfo* ris_ktxVulkanDeviceInfo_Create(
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator)
{
	if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE || queue == VK_NULL_HANDLE || cmdPool == VK_NULL_HANDLE)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxVulkanDeviceInfo_Create: physicalDevice, device, queue or cmdPool is null");
		return nullptr;
	}
	return ktxVulkanDeviceInfo_Create(physicalDevice, device, queue, cmdPool, pAllocator);
}

API_EXPORT KTX_error_code ris_ktxVulkanDeviceInfo_ConstructEx(
	ktxVulkanDeviceInfo* This,
	VkInstance instance,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator,
	const ktxVulkanFunctions* pFunctions)
{
	if (This == nullptr || physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE || queue == VK_NULL_HANDLE || cmdPool == VK_NULL_HANDLE)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxVulkanDeviceInfo_ConstructEx: This, physicalDevice, device, queue or cmdPool is null");
		return KTX_INVALID_VALUE;
	}
	return ktxVulkanDeviceInfo_ConstructEx(This, instance, physicalDevice, device, queue, cmdPool, pAllocator, pFunctions);
}

API_EXPORT KTX_error_code ris_ktxVulkanDeviceInfo_Construct(
	ktxVulkanDeviceInfo* This,
	VkPhysicalDevice physicalDevice,
	VkDevice device,
	VkQueue queue,
	VkCommandPool cmdPool,
	const VkAllocationCallbacks* pAllocator)
{
	if (This == nullptr || physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE || queue == VK_NULL_HANDLE || cmdPool == VK_NULL_HANDLE)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxVulkanDeviceInfo_Construct: This, physicalDevice, device, queue or cmdPool is null");
		return KTX_INVALID_VALUE;
	}
	return ktxVulkanDeviceInfo_Construct(This, physicalDevice, device, queue, cmdPool, pAllocator);
}

API_EXPORT void ris_ktxVulkanDeviceInfo_Destruct(ktxVulkanDeviceInfo* This)
{
	if (This == nullptr) return;
	ktxVulkanDeviceInfo_Destruct(This);
}

API_EXPORT void ris_ktxVulkanDeviceInfo_Destroy(ktxVulkanDeviceInfo* This)
{
	if (This == nullptr) return;
	ktxVulkanDeviceInfo_Destroy(This);
}

API_EXPORT KTX_error_code ris_ktxTexture2_VkUpload(ktxTexture2* texture, ktxVulkanDeviceInfo* vdi, ktxVulkanTexture* vkTexture)
{
	if (texture == nullptr || vdi == nullptr || vkTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_VkUpload: texture, vdi or vkTexture is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_VkUpload(texture, vdi, vkTexture);
}

API_EXPORT KTX_error_code ris_ktxTexture2_VkUploadEx(
	ktxTexture2* This,
	ktxVulkanDeviceInfo* vdi,
	ktxVulkanTexture* vkTexture,
	VkImageTiling tiling,
	VkImageUsageFlags usageFlags,
	VkImageLayout finalLayout)
{
	if (This == nullptr || vdi == nullptr || vkTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_VkUploadEx: This, vdi or vkTexture is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_VkUploadEx(This, vdi, vkTexture, tiling, usageFlags, finalLayout);
}

API_EXPORT void ris_ktxVulkanTexture_Destruct(ktxVulkanTexture* This, VkDevice device, const VkAllocationCallbacks* pAllocator)
{
	if (This == nullptr || device == VK_NULL_HANDLE) return;
	ktxVulkanTexture_Destruct(This, device, pAllocator);
}

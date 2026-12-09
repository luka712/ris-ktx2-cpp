// examples/sdl3_vulkan/vulkan.hpp
// SDL3 window + Vulkan 1.0 device/swapchain, and a fullscreen-quad pipeline for displaying a ktxVulkanTexture.
#pragma once

#include <volk.h>
#include "ris_ktxVulkan.hpp"
#include <SDL3/SDL.h>
#include <vector>

struct VulkanApp
{
	SDL_Window* window = nullptr;
	VkInstance instance = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	uint32_t queueFamily = 0;
	VkDevice device = VK_NULL_HANDLE;
	VkQueue queue = VK_NULL_HANDLE;
	VkCommandPool commandPool = VK_NULL_HANDLE;

	VkSurfaceFormatKHR surfaceFormat = {};
	VkRenderPass renderPass = VK_NULL_HANDLE;
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkExtent2D extent = {};
	std::vector<VkImageView> swapchainViews;
	std::vector<VkFramebuffer> framebuffers;
	std::vector<VkSemaphore> renderFinished;
	bool swapchainValid = false;

	VkImageView textureView = VK_NULL_HANDLE;
	VkSampler sampler = VK_NULL_HANDLE;
	VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkPipeline pipeline = VK_NULL_HANDLE;

	VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
	VkSemaphore imageAvailable = VK_NULL_HANDLE;
	VkFence frameFence = VK_NULL_HANDLE;
};

/**
 * @brief Create an SDL window with a Vulkan instance/device, render pass and command pool (via volk + SDL).
 * @param app   Filled on success; destroy with vulkan_Shutdown().
 * @param title Window title.
 * @param width Initial window width in pixels.
 * @param height Initial window height in pixels.
 * @return true on success.
 */
bool vulkan_Init(VulkanApp* app, const char* title, int width, int height);

/**
 * @brief Destroy all Vulkan and SDL resources owned by @p app. Safe on a partially initialized app.
 * @note Does not call ris_ktxVulkanTexture_Destruct(); the caller owns the uploaded texture.
 */
void vulkan_Shutdown(VulkanApp* app);

/**
 * @brief Build sampler, image view, descriptors and the fullscreen-quad pipeline for an uploaded texture.
 * @param app     Initialized app (device and render pass must exist).
 * @param texture Result of ris_ktxTexture2_VkUpload(); must outlive the app or a later SetTexture/Shutdown.
 * @return true on success.
 */
bool vulkan_SetTexture(VulkanApp* app, const ktxVulkanTexture* texture);

/**
 * @brief Mark the swapchain for recreation (e.g. after SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED).
 */
void vulkan_InvalidateSwapchain(VulkanApp* app);

/**
 * @brief Acquire a swapchain image, draw the bound texture on a fullscreen quad, and present.
 * @return false on a fatal Vulkan error (caller should exit the loop).
 */
bool vulkan_DrawFrame(VulkanApp* app);

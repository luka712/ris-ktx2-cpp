// examples/sdl3_vulkan/vulkan.cpp

#include "vulkan.hpp"
#include "shaders.hpp"
#include <SDL3/SDL_vulkan.h>
#include <cstdio>
#include <cstring>

/**
 * @brief Print an error if a Vulkan call failed.
 * @param result The VkResult of the call.
 * @param what   Name of the call, for the message.
 * @return true if @p result is VK_SUCCESS.
 */
static bool check(VkResult result, const char* what)
{
	if (result != VK_SUCCESS)
		std::fprintf(stderr, "%s failed: VkResult %d\n", what, static_cast<int>(result));
	return result == VK_SUCCESS;
}

/**
 * @brief Create the Vulkan instance with the extensions SDL needs, and the validation layer if it is installed.
 */
static bool createInstance(VulkanApp* app)
{
	Uint32 extensionCount = 0;
	const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);

	const char* validationLayer = "VK_LAYER_KHRONOS_validation";
	uint32_t layerCount = 0;
	vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
	std::vector<VkLayerProperties> layers(layerCount);
	vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
	bool hasValidation = false;
	for (const VkLayerProperties& layer : layers)
		if (std::strcmp(layer.layerName, validationLayer) == 0) hasValidation = true;
	std::printf("Validation layer: %s\n", hasValidation ? "enabled" : "not installed");

	VkApplicationInfo appInfo = {};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "ris_ktx2 sdl3_vulkan";
	appInfo.apiVersion = VK_API_VERSION_1_0;

	VkInstanceCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledExtensionCount = extensionCount;
	createInfo.ppEnabledExtensionNames = extensions;
	createInfo.enabledLayerCount = hasValidation ? 1 : 0;
	createInfo.ppEnabledLayerNames = &validationLayer;
	return check(vkCreateInstance(&createInfo, nullptr, &app->instance), "vkCreateInstance");
}

/**
 * @brief Pick a GPU with a queue family that supports graphics and presenting to the surface (CPU devices last).
 */
static bool pickPhysicalDevice(VulkanApp* app)
{
	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(app->instance, &deviceCount, nullptr);
	std::vector<VkPhysicalDevice> devices(deviceCount);
	vkEnumeratePhysicalDevices(app->instance, &deviceCount, devices.data());

	for (int pass = 0; pass < 2 && app->physicalDevice == VK_NULL_HANDLE; pass++)
	{
		for (VkPhysicalDevice device : devices)
		{
			VkPhysicalDeviceProperties properties = {};
			vkGetPhysicalDeviceProperties(device, &properties);
			if (pass == 0 && properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) continue;

			uint32_t familyCount = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, nullptr);
			std::vector<VkQueueFamilyProperties> families(familyCount);
			vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, families.data());
			for (uint32_t i = 0; i < familyCount; i++)
			{
				VkBool32 present = VK_FALSE;
				vkGetPhysicalDeviceSurfaceSupportKHR(device, i, app->surface, &present);
				if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present)
				{
					app->physicalDevice = device;
					app->queueFamily = i;
					std::printf("GPU: %s\n", properties.deviceName);
					break;
				}
			}
			if (app->physicalDevice != VK_NULL_HANDLE) break;
		}
	}
	if (app->physicalDevice == VK_NULL_HANDLE)
		std::fprintf(stderr, "No Vulkan device can present to the window\n");
	return app->physicalDevice != VK_NULL_HANDLE;
}

/**
 * @brief Create the logical device with one queue and VK_KHR_swapchain, and load its functions through volk.
 */
static bool createDevice(VulkanApp* app)
{
	float priority = 1.0f;
	VkDeviceQueueCreateInfo queueInfo = {};
	queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueInfo.queueFamilyIndex = app->queueFamily;
	queueInfo.queueCount = 1;
	queueInfo.pQueuePriorities = &priority;

	const char* swapchainExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
	VkDeviceCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.queueCreateInfoCount = 1;
	createInfo.pQueueCreateInfos = &queueInfo;
	createInfo.enabledExtensionCount = 1;
	createInfo.ppEnabledExtensionNames = &swapchainExtension;
	if (!check(vkCreateDevice(app->physicalDevice, &createInfo, nullptr, &app->device), "vkCreateDevice"))
		return false;
	volkLoadDevice(app->device);
	vkGetDeviceQueue(app->device, app->queueFamily, 0, &app->queue);
	return true;
}

/**
 * @brief Pick the swapchain format and create the render pass for it.
 */
static bool createRenderPass(VulkanApp* app)
{
	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &formatCount, nullptr);
	std::vector<VkSurfaceFormatKHR> formats(formatCount);
	vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &formatCount, formats.data());
	if (formatCount == 0) return false;
	app->surfaceFormat = formats[0];
	for (const VkSurfaceFormatKHR& format : formats)
	{
		// Other color spaces need VK_EXT_swapchain_colorspace, which is not enabled.
		if ((format.format == VK_FORMAT_B8G8R8A8_UNORM || format.format == VK_FORMAT_R8G8B8A8_UNORM) &&
		    format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
		{
			app->surfaceFormat = format;
			break;
		}
	}

	VkAttachmentDescription attachment = {};
	attachment.format = app->surfaceFormat.format;
	attachment.samples = VK_SAMPLE_COUNT_1_BIT;
	attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	VkAttachmentReference colorReference = {};
	colorReference.attachment = 0;
	colorReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpass = {};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorReference;

	// Wait for the acquired image (the acquire semaphore is waited at COLOR_ATTACHMENT_OUTPUT) before writing it.
	VkSubpassDependency dependency = {};
	dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
	dependency.dstSubpass = 0;
	dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

	VkRenderPassCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	createInfo.attachmentCount = 1;
	createInfo.pAttachments = &attachment;
	createInfo.subpassCount = 1;
	createInfo.pSubpasses = &subpass;
	createInfo.dependencyCount = 1;
	createInfo.pDependencies = &dependency;
	return check(vkCreateRenderPass(app->device, &createInfo, nullptr, &app->renderPass), "vkCreateRenderPass");
}

/**
 * @brief Destroy the swapchain's framebuffers, image views and present semaphores (not the swapchain itself).
 */
static void destroySwapchainResources(VulkanApp* app)
{
	for (VkFramebuffer framebuffer : app->framebuffers) vkDestroyFramebuffer(app->device, framebuffer, nullptr);
	for (VkImageView view : app->swapchainViews) vkDestroyImageView(app->device, view, nullptr);
	for (VkSemaphore semaphore : app->renderFinished) vkDestroySemaphore(app->device, semaphore, nullptr);
	app->framebuffers.clear();
	app->swapchainViews.clear();
	app->renderFinished.clear();
}

/**
 * @brief Create (or recreate) the swapchain with its image views, framebuffers and present semaphores.
 * @return true on success; false also when the window has no area (minimized).
 */
static bool createSwapchain(VulkanApp* app)
{
	vkDeviceWaitIdle(app->device);
	destroySwapchainResources(app);

	VkSurfaceCapabilitiesKHR capabilities = {};
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(app->physicalDevice, app->surface, &capabilities);
	app->extent = capabilities.currentExtent;
	if (app->extent.width == 0xFFFFFFFF) // the surface size follows the swapchain, so use the window size
	{
		int width = 0;
		int height = 0;
		SDL_GetWindowSizeInPixels(app->window, &width, &height);
		app->extent.width = SDL_clamp(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
		app->extent.height = SDL_clamp(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
	}
	if (app->extent.width == 0 || app->extent.height == 0) return false;

	uint32_t imageCount = capabilities.minImageCount + 1;
	if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) imageCount = capabilities.maxImageCount;

	VkCompositeAlphaFlagBitsKHR compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	for (VkCompositeAlphaFlagBitsKHR alpha : {VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
	                                          VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR})
	{
		if (capabilities.supportedCompositeAlpha & alpha)
		{
			compositeAlpha = alpha;
			break;
		}
	}

	VkSwapchainKHR oldSwapchain = app->swapchain;
	VkSwapchainCreateInfoKHR createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	createInfo.surface = app->surface;
	createInfo.minImageCount = imageCount;
	createInfo.imageFormat = app->surfaceFormat.format;
	createInfo.imageColorSpace = app->surfaceFormat.colorSpace;
	createInfo.imageExtent = app->extent;
	createInfo.imageArrayLayers = 1;
	createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	createInfo.preTransform = capabilities.currentTransform;
	createInfo.compositeAlpha = compositeAlpha;
	createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR; // always supported, vsync
	createInfo.clipped = VK_TRUE;
	createInfo.oldSwapchain = oldSwapchain;
	VkResult result = vkCreateSwapchainKHR(app->device, &createInfo, nullptr, &app->swapchain);
	if (oldSwapchain != VK_NULL_HANDLE) vkDestroySwapchainKHR(app->device, oldSwapchain, nullptr);
	if (!check(result, "vkCreateSwapchainKHR"))
	{
		app->swapchain = VK_NULL_HANDLE;
		return false;
	}

	uint32_t count = 0;
	vkGetSwapchainImagesKHR(app->device, app->swapchain, &count, nullptr);
	std::vector<VkImage> images(count);
	vkGetSwapchainImagesKHR(app->device, app->swapchain, &count, images.data());

	app->swapchainViews.resize(count);
	app->framebuffers.resize(count);
	app->renderFinished.resize(count);
	for (uint32_t i = 0; i < count; i++)
	{
		VkImageViewCreateInfo viewInfo = {};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = images[i];
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = app->surfaceFormat.format;
		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.layerCount = 1;
		vkCreateImageView(app->device, &viewInfo, nullptr, &app->swapchainViews[i]);

		VkFramebufferCreateInfo framebufferInfo = {};
		framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		framebufferInfo.renderPass = app->renderPass;
		framebufferInfo.attachmentCount = 1;
		framebufferInfo.pAttachments = &app->swapchainViews[i];
		framebufferInfo.width = app->extent.width;
		framebufferInfo.height = app->extent.height;
		framebufferInfo.layers = 1;
		vkCreateFramebuffer(app->device, &framebufferInfo, nullptr, &app->framebuffers[i]);

		VkSemaphoreCreateInfo semaphoreInfo = {};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		vkCreateSemaphore(app->device, &semaphoreInfo, nullptr, &app->renderFinished[i]);
	}
	return true;
}

/**
 * @brief Create a shader module from SPIR-V words.
 */
static VkShaderModule createShaderModule(VulkanApp* app, const uint32_t* code, size_t size)
{
	VkShaderModuleCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.codeSize = size;
	createInfo.pCode = code;
	VkShaderModule module = VK_NULL_HANDLE;
	check(vkCreateShaderModule(app->device, &createInfo, nullptr, &module), "vkCreateShaderModule");
	return module;
}

/**
 * @brief Create the fullscreen-quad pipeline: no vertex input, one combined image sampler, dynamic viewport/scissor.
 */
static VkPipeline createPipeline(VulkanApp* app, VkPipelineLayout pipelineLayout)
{
	VkShaderModule vertexModule = createShaderModule(app, s_vertexSpirv, sizeof(s_vertexSpirv));
	VkShaderModule fragmentModule = createShaderModule(app, s_fragmentSpirv, sizeof(s_fragmentSpirv));

	VkPipelineShaderStageCreateInfo stages[2] = {};
	stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].module = vertexModule;
	stages[0].pName = "main";
	stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].module = fragmentModule;
	stages[1].pName = "main";

	VkPipelineVertexInputStateCreateInfo vertexInput = {};
	vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
	inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	VkPipelineViewportStateCreateInfo viewportState = {};
	viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	VkPipelineRasterizationStateCreateInfo rasterization = {};
	rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterization.polygonMode = VK_POLYGON_MODE_FILL;
	rasterization.cullMode = VK_CULL_MODE_NONE;
	rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterization.lineWidth = 1.0f;

	VkPipelineMultisampleStateCreateInfo multisample = {};
	multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	VkPipelineColorBlendAttachmentState blendAttachment = {};
	blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	VkPipelineColorBlendStateCreateInfo colorBlend = {};
	colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlend.attachmentCount = 1;
	colorBlend.pAttachments = &blendAttachment;

	VkDynamicState dynamicStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	VkPipelineDynamicStateCreateInfo dynamicState = {};
	dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = 2;
	dynamicState.pDynamicStates = dynamicStates;

	VkGraphicsPipelineCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	createInfo.stageCount = 2;
	createInfo.pStages = stages;
	createInfo.pVertexInputState = &vertexInput;
	createInfo.pInputAssemblyState = &inputAssembly;
	createInfo.pViewportState = &viewportState;
	createInfo.pRasterizationState = &rasterization;
	createInfo.pMultisampleState = &multisample;
	createInfo.pColorBlendState = &colorBlend;
	createInfo.pDynamicState = &dynamicState;
	createInfo.layout = pipelineLayout;
	createInfo.renderPass = app->renderPass;

	VkPipeline pipeline = VK_NULL_HANDLE;
	check(vkCreateGraphicsPipelines(app->device, VK_NULL_HANDLE, 1, &createInfo, nullptr, &pipeline), "vkCreateGraphicsPipelines");
	vkDestroyShaderModule(app->device, vertexModule, nullptr);
	vkDestroyShaderModule(app->device, fragmentModule, nullptr);
	return pipeline;
}

/**
 * @brief Destroy texture display resources (view, sampler, descriptors, pipeline).
 */
static void destroyTextureResources(VulkanApp* app)
{
	if (app->device == VK_NULL_HANDLE) return;
	vkDeviceWaitIdle(app->device);
	if (app->pipeline != VK_NULL_HANDLE)
	{
		vkDestroyPipeline(app->device, app->pipeline, nullptr);
		app->pipeline = VK_NULL_HANDLE;
	}
	if (app->pipelineLayout != VK_NULL_HANDLE)
	{
		vkDestroyPipelineLayout(app->device, app->pipelineLayout, nullptr);
		app->pipelineLayout = VK_NULL_HANDLE;
	}
	if (app->descriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(app->device, app->descriptorPool, nullptr);
		app->descriptorPool = VK_NULL_HANDLE;
		app->descriptorSet = VK_NULL_HANDLE;
	}
	if (app->setLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(app->device, app->setLayout, nullptr);
		app->setLayout = VK_NULL_HANDLE;
	}
	if (app->sampler != VK_NULL_HANDLE)
	{
		vkDestroySampler(app->device, app->sampler, nullptr);
		app->sampler = VK_NULL_HANDLE;
	}
	if (app->textureView != VK_NULL_HANDLE)
	{
		vkDestroyImageView(app->device, app->textureView, nullptr);
		app->textureView = VK_NULL_HANDLE;
	}
}

bool vulkan_Init(VulkanApp* app, const char* title, int width, int height)
{
	if (app == nullptr) return false;

	app->window = SDL_CreateWindow(title, width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
	if (app->window == nullptr)
	{
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		return false;
	}

	// SDL loaded the Vulkan loader for the window; volk resolves every Vulkan function through it.
	volkInitializeCustom(reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr()));
	if (!createInstance(app))
	{
		vulkan_Shutdown(app);
		return false;
	}
	volkLoadInstance(app->instance);

	if (!SDL_Vulkan_CreateSurface(app->window, app->instance, nullptr, &app->surface))
	{
		std::fprintf(stderr, "SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError());
		vulkan_Shutdown(app);
		return false;
	}
	if (!pickPhysicalDevice(app) || !createDevice(app) || !createRenderPass(app))
	{
		vulkan_Shutdown(app);
		return false;
	}

	VkCommandPoolCreateInfo poolInfo = {};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = app->queueFamily;
	if (!check(vkCreateCommandPool(app->device, &poolInfo, nullptr, &app->commandPool), "vkCreateCommandPool"))
	{
		vulkan_Shutdown(app);
		return false;
	}

	VkCommandBufferAllocateInfo commandBufferInfo = {};
	commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferInfo.commandPool = app->commandPool;
	commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	commandBufferInfo.commandBufferCount = 1;
	vkAllocateCommandBuffers(app->device, &commandBufferInfo, &app->commandBuffer);

	VkSemaphoreCreateInfo semaphoreInfo = {};
	semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	vkCreateSemaphore(app->device, &semaphoreInfo, nullptr, &app->imageAvailable);

	VkFenceCreateInfo fenceInfo = {};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
	vkCreateFence(app->device, &fenceInfo, nullptr, &app->frameFence);

	app->swapchainValid = createSwapchain(app);
	return true;
}

void vulkan_Shutdown(VulkanApp* app)
{
	if (app == nullptr) return;

	if (app->device != VK_NULL_HANDLE)
		vkDeviceWaitIdle(app->device);

	destroyTextureResources(app);
	destroySwapchainResources(app);

	if (app->device != VK_NULL_HANDLE)
	{
		if (app->swapchain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(app->device, app->swapchain, nullptr);
			app->swapchain = VK_NULL_HANDLE;
		}
		if (app->frameFence != VK_NULL_HANDLE)
		{
			vkDestroyFence(app->device, app->frameFence, nullptr);
			app->frameFence = VK_NULL_HANDLE;
		}
		if (app->imageAvailable != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(app->device, app->imageAvailable, nullptr);
			app->imageAvailable = VK_NULL_HANDLE;
		}
		if (app->commandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(app->device, app->commandPool, nullptr);
			app->commandPool = VK_NULL_HANDLE;
			app->commandBuffer = VK_NULL_HANDLE;
		}
		if (app->renderPass != VK_NULL_HANDLE)
		{
			vkDestroyRenderPass(app->device, app->renderPass, nullptr);
			app->renderPass = VK_NULL_HANDLE;
		}
		vkDestroyDevice(app->device, nullptr);
		app->device = VK_NULL_HANDLE;
		app->queue = VK_NULL_HANDLE;
	}

	if (app->instance != VK_NULL_HANDLE)
	{
		if (app->surface != VK_NULL_HANDLE)
		{
			SDL_Vulkan_DestroySurface(app->instance, app->surface, nullptr);
			app->surface = VK_NULL_HANDLE;
		}
		vkDestroyInstance(app->instance, nullptr);
		app->instance = VK_NULL_HANDLE;
	}

	if (app->window != nullptr)
	{
		SDL_DestroyWindow(app->window);
		app->window = nullptr;
	}

	app->physicalDevice = VK_NULL_HANDLE;
	app->swapchainValid = false;
}

bool vulkan_SetTexture(VulkanApp* app, const ktxVulkanTexture* texture)
{
	if (app == nullptr || texture == nullptr || app->device == VK_NULL_HANDLE) return false;

	destroyTextureResources(app);

	VkImageViewCreateInfo viewInfo = {};
	viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	viewInfo.image = texture->image;
	viewInfo.viewType = texture->viewType;
	viewInfo.format = texture->imageFormat;
	viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	viewInfo.subresourceRange.levelCount = texture->levelCount;
	viewInfo.subresourceRange.layerCount = texture->layerCount;
	if (!check(vkCreateImageView(app->device, &viewInfo, nullptr, &app->textureView), "vkCreateImageView"))
		return false;

	VkSamplerCreateInfo samplerInfo = {};
	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.maxLod = static_cast<float>(texture->levelCount);
	if (!check(vkCreateSampler(app->device, &samplerInfo, nullptr, &app->sampler), "vkCreateSampler"))
	{
		destroyTextureResources(app);
		return false;
	}

	VkDescriptorSetLayoutBinding binding = {};
	binding.binding = 0;
	binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	binding.descriptorCount = 1;
	binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	VkDescriptorSetLayoutCreateInfo setLayoutInfo = {};
	setLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	setLayoutInfo.bindingCount = 1;
	setLayoutInfo.pBindings = &binding;
	vkCreateDescriptorSetLayout(app->device, &setLayoutInfo, nullptr, &app->setLayout);

	VkDescriptorPoolSize poolSize = {};
	poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	poolSize.descriptorCount = 1;
	VkDescriptorPoolCreateInfo descriptorPoolInfo = {};
	descriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	descriptorPoolInfo.maxSets = 1;
	descriptorPoolInfo.poolSizeCount = 1;
	descriptorPoolInfo.pPoolSizes = &poolSize;
	vkCreateDescriptorPool(app->device, &descriptorPoolInfo, nullptr, &app->descriptorPool);

	VkDescriptorSetAllocateInfo setInfo = {};
	setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	setInfo.descriptorPool = app->descriptorPool;
	setInfo.descriptorSetCount = 1;
	setInfo.pSetLayouts = &app->setLayout;
	vkAllocateDescriptorSets(app->device, &setInfo, &app->descriptorSet);

	VkDescriptorImageInfo imageInfo = {};
	imageInfo.sampler = app->sampler;
	imageInfo.imageView = app->textureView;
	imageInfo.imageLayout = texture->imageLayout; // VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL from ris_ktxTexture2_VkUpload
	VkWriteDescriptorSet write = {};
	write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet = app->descriptorSet;
	write.dstBinding = 0;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &imageInfo;
	vkUpdateDescriptorSets(app->device, 1, &write, 0, nullptr);

	VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
	pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.setLayoutCount = 1;
	pipelineLayoutInfo.pSetLayouts = &app->setLayout;
	vkCreatePipelineLayout(app->device, &pipelineLayoutInfo, nullptr, &app->pipelineLayout);

	app->pipeline = createPipeline(app, app->pipelineLayout);
	if (app->pipeline == VK_NULL_HANDLE)
	{
		destroyTextureResources(app);
		return false;
	}
	return true;
}

void vulkan_InvalidateSwapchain(VulkanApp* app)
{
	if (app != nullptr) app->swapchainValid = false;
}

bool vulkan_DrawFrame(VulkanApp* app)
{
	if (app == nullptr || app->pipeline == VK_NULL_HANDLE) return false;

	if (!app->swapchainValid)
	{
		app->swapchainValid = createSwapchain(app);
		if (!app->swapchainValid)
		{
			SDL_Delay(10); // minimized
			return true;
		}
	}

	vkWaitForFences(app->device, 1, &app->frameFence, VK_TRUE, UINT64_MAX);
	uint32_t imageIndex = 0;
	VkResult acquire = vkAcquireNextImageKHR(app->device, app->swapchain, UINT64_MAX, app->imageAvailable, VK_NULL_HANDLE, &imageIndex);
	if (acquire == VK_ERROR_OUT_OF_DATE_KHR)
	{
		app->swapchainValid = false;
		return true;
	}
	if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR)
	{
		check(acquire, "vkAcquireNextImageKHR");
		return false;
	}
	vkResetFences(app->device, 1, &app->frameFence);

	vkResetCommandBuffer(app->commandBuffer, 0);
	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(app->commandBuffer, &beginInfo);

	VkClearValue clearColor = {};
	clearColor.color.float32[0] = 0.1f;
	clearColor.color.float32[1] = 0.1f;
	clearColor.color.float32[2] = 0.1f;
	clearColor.color.float32[3] = 1.0f;
	VkRenderPassBeginInfo passInfo = {};
	passInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	passInfo.renderPass = app->renderPass;
	passInfo.framebuffer = app->framebuffers[imageIndex];
	passInfo.renderArea.extent = app->extent;
	passInfo.clearValueCount = 1;
	passInfo.pClearValues = &clearColor;
	vkCmdBeginRenderPass(app->commandBuffer, &passInfo, VK_SUBPASS_CONTENTS_INLINE);

	VkViewport viewport = {};
	viewport.width = static_cast<float>(app->extent.width);
	viewport.height = static_cast<float>(app->extent.height);
	viewport.maxDepth = 1.0f;
	VkRect2D scissor = {};
	scissor.extent = app->extent;
	vkCmdSetViewport(app->commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(app->commandBuffer, 0, 1, &scissor);
	vkCmdBindPipeline(app->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, app->pipeline);
	vkCmdBindDescriptorSets(app->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, app->pipelineLayout, 0, 1, &app->descriptorSet, 0, nullptr);
	vkCmdDraw(app->commandBuffer, 6, 1, 0, 0);
	vkCmdEndRenderPass(app->commandBuffer);
	vkEndCommandBuffer(app->commandBuffer);

	VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submitInfo = {};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &app->imageAvailable;
	submitInfo.pWaitDstStageMask = &waitStage;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &app->commandBuffer;
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &app->renderFinished[imageIndex];
	if (!check(vkQueueSubmit(app->queue, 1, &submitInfo, app->frameFence), "vkQueueSubmit"))
		return false;

	VkPresentInfoKHR presentInfo = {};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &app->renderFinished[imageIndex];
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &app->swapchain;
	presentInfo.pImageIndices = &imageIndex;
	VkResult present = vkQueuePresentKHR(app->queue, &presentInfo);
	if (present == VK_ERROR_OUT_OF_DATE_KHR || present == VK_SUBOPTIMAL_KHR)
		app->swapchainValid = false;
	else if (!check(present, "vkQueuePresentKHR"))
		return false;
	return true;
}

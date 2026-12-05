// examples/sdl3_vulkan/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_VkUpload and draws it on a fullscreen quad (Vulkan 1.0).
// Usage: sdl3_vulkan [file.ktx2]
// Enables VK_LAYER_KHRONOS_validation when it is installed.

// volk first: it defines VK_NO_PROTOTYPES and declares every Vulkan function as a pointer it loads at runtime.
#include <volk.h>
#include "ris_ktxVulkan.hpp"
#include "ris_ktx.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "shaders.hpp"
#include <cstdio>
#include <cstring>
#include <vector>

static SDL_Window* s_window = nullptr;
static VkInstance s_instance = VK_NULL_HANDLE;
static VkSurfaceKHR s_surface = VK_NULL_HANDLE;
static VkPhysicalDevice s_physicalDevice = VK_NULL_HANDLE;
static uint32_t s_queueFamily = 0;
static VkDevice s_device = VK_NULL_HANDLE;
static VkQueue s_queue = VK_NULL_HANDLE;
static VkSurfaceFormatKHR s_surfaceFormat = {};
static VkRenderPass s_renderPass = VK_NULL_HANDLE;

// Swapchain and everything that depends on it, recreated on resize.
static VkSwapchainKHR s_swapchain = VK_NULL_HANDLE;
static VkExtent2D s_extent = {};
static std::vector<VkImageView> s_swapchainViews;
static std::vector<VkFramebuffer> s_framebuffers;
static std::vector<VkSemaphore> s_renderFinished; // one per swapchain image, signaled for vkQueuePresentKHR

/**
 * @brief Print an error if a Vulkan call failed.
 * @param result The VkResult of the call.
 * @param what   Name of the call, for the message.
 * @return true if @p result is VK_SUCCESS.
 * @note AI-generated documentation.
 */
static bool check(VkResult result, const char* what)
{
    if (result != VK_SUCCESS)
        std::fprintf(stderr, "%s failed: VkResult %d\n", what, static_cast<int>(result));
    return result == VK_SUCCESS;
}

/**
 * @brief Create the Vulkan instance with the extensions SDL needs, and the validation layer if it is installed.
 * @return true on success.
 * @note AI-generated documentation.
 */
static bool createInstance()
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
    return check(vkCreateInstance(&createInfo, nullptr, &s_instance), "vkCreateInstance");
}

/**
 * @brief Pick a GPU with a queue family that supports graphics and presenting to the surface (CPU devices last).
 * @return true if one was found.
 * @note AI-generated documentation.
 */
static bool pickPhysicalDevice()
{
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(s_instance, &deviceCount, nullptr);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(s_instance, &deviceCount, devices.data());

    for (int pass = 0; pass < 2 && s_physicalDevice == VK_NULL_HANDLE; pass++)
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
                vkGetPhysicalDeviceSurfaceSupportKHR(device, i, s_surface, &present);
                if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present)
                {
                    s_physicalDevice = device;
                    s_queueFamily = i;
                    std::printf("GPU: %s\n", properties.deviceName);
                    break;
                }
            }
            if (s_physicalDevice != VK_NULL_HANDLE) break;
        }
    }
    if (s_physicalDevice == VK_NULL_HANDLE)
        std::fprintf(stderr, "No Vulkan device can present to the window\n");
    return s_physicalDevice != VK_NULL_HANDLE;
}

/**
 * @brief Create the logical device with one queue and VK_KHR_swapchain, and load its functions through volk.
 * @return true on success.
 * @note AI-generated documentation.
 */
static bool createDevice()
{
    float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo = {};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = s_queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    const char* swapchainExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    VkDeviceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = 1;
    createInfo.pQueueCreateInfos = &queueInfo;
    createInfo.enabledExtensionCount = 1;
    createInfo.ppEnabledExtensionNames = &swapchainExtension;
    if (!check(vkCreateDevice(s_physicalDevice, &createInfo, nullptr, &s_device), "vkCreateDevice"))
        return false;
    volkLoadDevice(s_device);
    vkGetDeviceQueue(s_device, s_queueFamily, 0, &s_queue);
    return true;
}

/**
 * @brief Pick the swapchain format (B8G8R8A8/R8G8B8A8 UNORM with the sRGB color space if available, else the first)
 *        and create the render pass for it.
 * @return true on success.
 * @note AI-generated documentation.
 */
static bool createRenderPass()
{
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(s_physicalDevice, s_surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(s_physicalDevice, s_surface, &formatCount, formats.data());
    if (formatCount == 0) return false;
    s_surfaceFormat = formats[0];
    for (const VkSurfaceFormatKHR& format : formats)
    {
        // Other color spaces need VK_EXT_swapchain_colorspace, which is not enabled.
        if ((format.format == VK_FORMAT_B8G8R8A8_UNORM || format.format == VK_FORMAT_R8G8B8A8_UNORM) &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            s_surfaceFormat = format;
            break;
        }
    }

    VkAttachmentDescription attachment = {};
    attachment.format = s_surfaceFormat.format;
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
    return check(vkCreateRenderPass(s_device, &createInfo, nullptr, &s_renderPass), "vkCreateRenderPass");
}

/**
 * @brief Destroy the swapchain's framebuffers, image views and present semaphores (not the swapchain itself).
 * @note AI-generated documentation.
 */
static void destroySwapchainResources()
{
    for (VkFramebuffer framebuffer : s_framebuffers) vkDestroyFramebuffer(s_device, framebuffer, nullptr);
    for (VkImageView view : s_swapchainViews) vkDestroyImageView(s_device, view, nullptr);
    for (VkSemaphore semaphore : s_renderFinished) vkDestroySemaphore(s_device, semaphore, nullptr);
    s_framebuffers.clear();
    s_swapchainViews.clear();
    s_renderFinished.clear();
}

/**
 * @brief Create (or recreate, after a resize) the swapchain with its image views, framebuffers and present semaphores.
 * @return true on success; false also when the window has no area (minimized), so drawing is skipped.
 * @note AI-generated documentation.
 */
static bool createSwapchain()
{
    vkDeviceWaitIdle(s_device);
    destroySwapchainResources();

    VkSurfaceCapabilitiesKHR capabilities = {};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(s_physicalDevice, s_surface, &capabilities);
    s_extent = capabilities.currentExtent;
    if (s_extent.width == 0xFFFFFFFF) // the surface size follows the swapchain, so use the window size
    {
        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(s_window, &width, &height);
        s_extent.width = SDL_clamp(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        s_extent.height = SDL_clamp(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }
    if (s_extent.width == 0 || s_extent.height == 0) return false;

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

    VkSwapchainKHR oldSwapchain = s_swapchain;
    VkSwapchainCreateInfoKHR createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = s_surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = s_surfaceFormat.format;
    createInfo.imageColorSpace = s_surfaceFormat.colorSpace;
    createInfo.imageExtent = s_extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = compositeAlpha;
    createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR; // always supported, vsync
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = oldSwapchain;
    VkResult result = vkCreateSwapchainKHR(s_device, &createInfo, nullptr, &s_swapchain);
    if (oldSwapchain != VK_NULL_HANDLE) vkDestroySwapchainKHR(s_device, oldSwapchain, nullptr);
    if (!check(result, "vkCreateSwapchainKHR"))
    {
        s_swapchain = VK_NULL_HANDLE;
        return false;
    }

    uint32_t count = 0;
    vkGetSwapchainImagesKHR(s_device, s_swapchain, &count, nullptr);
    std::vector<VkImage> images(count);
    vkGetSwapchainImagesKHR(s_device, s_swapchain, &count, images.data());

    s_swapchainViews.resize(count);
    s_framebuffers.resize(count);
    s_renderFinished.resize(count);
    for (uint32_t i = 0; i < count; i++)
    {
        VkImageViewCreateInfo viewInfo = {};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = images[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = s_surfaceFormat.format;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;
        vkCreateImageView(s_device, &viewInfo, nullptr, &s_swapchainViews[i]);

        VkFramebufferCreateInfo framebufferInfo = {};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = s_renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = &s_swapchainViews[i];
        framebufferInfo.width = s_extent.width;
        framebufferInfo.height = s_extent.height;
        framebufferInfo.layers = 1;
        vkCreateFramebuffer(s_device, &framebufferInfo, nullptr, &s_framebuffers[i]);

        VkSemaphoreCreateInfo semaphoreInfo = {};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        vkCreateSemaphore(s_device, &semaphoreInfo, nullptr, &s_renderFinished[i]);
    }
    return true;
}

/**
 * @brief Create a shader module from SPIR-V words.
 * @param code SPIR-V.
 * @param size Size of @p code in bytes.
 * @return The shader module, or VK_NULL_HANDLE on failure.
 * @note AI-generated documentation.
 */
static VkShaderModule createShaderModule(const uint32_t* code, size_t size)
{
    VkShaderModuleCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = size;
    createInfo.pCode = code;
    VkShaderModule module = VK_NULL_HANDLE;
    check(vkCreateShaderModule(s_device, &createInfo, nullptr, &module), "vkCreateShaderModule");
    return module;
}

/**
 * @brief Create the fullscreen-quad pipeline: no vertex input, one combined image sampler, dynamic viewport and scissor.
 * @param pipelineLayout The pipeline layout with the texture's descriptor set layout.
 * @return The pipeline, or VK_NULL_HANDLE on failure.
 * @note AI-generated documentation.
 */
static VkPipeline createPipeline(VkPipelineLayout pipelineLayout)
{
    VkShaderModule vertexModule = createShaderModule(s_vertexSpirv, sizeof(s_vertexSpirv));
    VkShaderModule fragmentModule = createShaderModule(s_fragmentSpirv, sizeof(s_fragmentSpirv));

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
    createInfo.renderPass = s_renderPass;

    VkPipeline pipeline = VK_NULL_HANDLE;
    check(vkCreateGraphicsPipelines(s_device, VK_NULL_HANDLE, 1, &createInfo, nullptr, &pipeline), "vkCreateGraphicsPipelines");
    vkDestroyShaderModule(s_device, vertexModule, nullptr);
    vkDestroyShaderModule(s_device, fragmentModule, nullptr);
    return pipeline;
}

/**
 * @brief Open a window, load the .ktx2 from argv[1] (or the default asset) and draw it until the window is closed.
 * @note AI-generated documentation.
 */
int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : RIS_KTX2_EXAMPLE_ASSET;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    s_window = SDL_CreateWindow("ris_ktx2 - SDL3 Vulkan", 800, 600, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (s_window == nullptr)
    {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // SDL loaded the Vulkan loader for the window; volk resolves every Vulkan function through it.
    volkInitializeCustom(reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr()));
    if (!createInstance())
    {
        SDL_DestroyWindow(s_window);
        SDL_Quit();
        return 1;
    }
    volkLoadInstance(s_instance);
    if (!SDL_Vulkan_CreateSurface(s_window, s_instance, nullptr, &s_surface))
    {
        std::fprintf(stderr, "SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError());
        return 1;
    }
    if (!pickPhysicalDevice() || !createDevice() || !createRenderPass())
        return 1;

    VkCommandPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = s_queueFamily;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    if (!check(vkCreateCommandPool(s_device, &poolInfo, nullptr, &commandPool), "vkCreateCommandPool"))
        return 1;

    // Load the texture and transcode Basis Universal data to plain RGBA8, which every Vulkan driver can sample.
    ktxTexture2* ktx = nullptr;
    KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
    if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
        result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);

    // libktx resolves its Vulkan functions through vkGetInstanceProcAddr (volk's, loaded from SDL above).
    ktxVulkanTexture vkTexture = {};
    if (result == KTX_SUCCESS)
    {
        ktxVulkanFunctions functions = {};
        functions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
        ktxVulkanDeviceInfo* vdi = ris_ktxVulkanDeviceInfo_CreateEx(s_instance, s_physicalDevice, s_device, s_queue,
                                                                    commandPool, nullptr, &functions);
        result = vdi != nullptr ? ris_ktxTexture2_VkUpload(ktx, vdi, &vkTexture) : KTX_LIBRARY_NOT_LINKED;
        ris_ktxVulkanDeviceInfo_Destroy(vdi);
    }
    if (result != KTX_SUCCESS)
    {
        std::fprintf(stderr, "Loading '%s' failed: %s\n", path, ris_ktxErrorString(result));
        if (ktx) ris_ktxTexture2_Destroy(ktx);
        return 1;
    }
    std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
                ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
    ris_ktxTexture2_Destroy(ktx);

    VkImageViewCreateInfo viewInfo = {};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = vkTexture.image;
    viewInfo.viewType = vkTexture.viewType;
    viewInfo.format = vkTexture.imageFormat;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = vkTexture.levelCount;
    viewInfo.subresourceRange.layerCount = vkTexture.layerCount;
    VkImageView textureView = VK_NULL_HANDLE;
    check(vkCreateImageView(s_device, &viewInfo, nullptr, &textureView), "vkCreateImageView");

    VkSamplerCreateInfo samplerInfo = {};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.maxLod = static_cast<float>(vkTexture.levelCount);
    VkSampler sampler = VK_NULL_HANDLE;
    check(vkCreateSampler(s_device, &samplerInfo, nullptr, &sampler), "vkCreateSampler");

    VkDescriptorSetLayoutBinding binding = {};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo setLayoutInfo = {};
    setLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    setLayoutInfo.bindingCount = 1;
    setLayoutInfo.pBindings = &binding;
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    vkCreateDescriptorSetLayout(s_device, &setLayoutInfo, nullptr, &setLayout);

    VkDescriptorPoolSize poolSize = {};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 1;
    VkDescriptorPoolCreateInfo descriptorPoolInfo = {};
    descriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolInfo.maxSets = 1;
    descriptorPoolInfo.poolSizeCount = 1;
    descriptorPoolInfo.pPoolSizes = &poolSize;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    vkCreateDescriptorPool(s_device, &descriptorPoolInfo, nullptr, &descriptorPool);

    VkDescriptorSetAllocateInfo setInfo = {};
    setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    setInfo.descriptorPool = descriptorPool;
    setInfo.descriptorSetCount = 1;
    setInfo.pSetLayouts = &setLayout;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    vkAllocateDescriptorSets(s_device, &setInfo, &descriptorSet);

    VkDescriptorImageInfo imageInfo = {};
    imageInfo.sampler = sampler;
    imageInfo.imageView = textureView;
    imageInfo.imageLayout = vkTexture.imageLayout; // VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL from ris_ktxTexture2_VkUpload
    VkWriteDescriptorSet write = {};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = descriptorSet;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &imageInfo;
    vkUpdateDescriptorSets(s_device, 1, &write, 0, nullptr);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &setLayout;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    vkCreatePipelineLayout(s_device, &pipelineLayoutInfo, nullptr, &pipelineLayout);
    VkPipeline pipeline = createPipeline(pipelineLayout);
    if (pipeline == VK_NULL_HANDLE)
        return 1;

    VkCommandBufferAllocateInfo commandBufferInfo = {};
    commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    commandBufferInfo.commandPool = commandPool;
    commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    commandBufferInfo.commandBufferCount = 1;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(s_device, &commandBufferInfo, &commandBuffer);

    VkSemaphoreCreateInfo semaphoreInfo = {};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkSemaphore imageAvailable = VK_NULL_HANDLE;
    vkCreateSemaphore(s_device, &semaphoreInfo, nullptr, &imageAvailable);
    VkFenceCreateInfo fenceInfo = {};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkFence frameFence = VK_NULL_HANDLE;
    vkCreateFence(s_device, &fenceInfo, nullptr, &frameFence);

    bool swapchainValid = createSwapchain();
    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
            if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) swapchainValid = false;
        }
        if (!swapchainValid)
        {
            swapchainValid = createSwapchain();
            if (!swapchainValid)
            {
                SDL_Delay(10); // minimized
                continue;
            }
        }

        vkWaitForFences(s_device, 1, &frameFence, VK_TRUE, UINT64_MAX);
        uint32_t imageIndex = 0;
        VkResult acquire = vkAcquireNextImageKHR(s_device, s_swapchain, UINT64_MAX, imageAvailable, VK_NULL_HANDLE, &imageIndex);
        if (acquire == VK_ERROR_OUT_OF_DATE_KHR)
        {
            swapchainValid = false;
            continue;
        }
        if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR)
        {
            check(acquire, "vkAcquireNextImageKHR");
            break;
        }
        vkResetFences(s_device, 1, &frameFence);

        vkResetCommandBuffer(commandBuffer, 0);
        VkCommandBufferBeginInfo beginInfo = {};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(commandBuffer, &beginInfo);

        VkClearValue clearColor = {};
        clearColor.color.float32[0] = 0.1f;
        clearColor.color.float32[1] = 0.1f;
        clearColor.color.float32[2] = 0.1f;
        clearColor.color.float32[3] = 1.0f;
        VkRenderPassBeginInfo passInfo = {};
        passInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        passInfo.renderPass = s_renderPass;
        passInfo.framebuffer = s_framebuffers[imageIndex];
        passInfo.renderArea.extent = s_extent;
        passInfo.clearValueCount = 1;
        passInfo.pClearValues = &clearColor;
        vkCmdBeginRenderPass(commandBuffer, &passInfo, VK_SUBPASS_CONTENTS_INLINE);

        VkViewport viewport = {};
        viewport.width = static_cast<float>(s_extent.width);
        viewport.height = static_cast<float>(s_extent.height);
        viewport.maxDepth = 1.0f;
        VkRect2D scissor = {};
        scissor.extent = s_extent;
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSet, 0, nullptr);
        vkCmdDraw(commandBuffer, 6, 1, 0, 0);
        vkCmdEndRenderPass(commandBuffer);
        vkEndCommandBuffer(commandBuffer);

        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submitInfo = {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &imageAvailable;
        submitInfo.pWaitDstStageMask = &waitStage;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &s_renderFinished[imageIndex];
        if (!check(vkQueueSubmit(s_queue, 1, &submitInfo, frameFence), "vkQueueSubmit"))
            break;

        VkPresentInfoKHR presentInfo = {};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &s_renderFinished[imageIndex];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &s_swapchain;
        presentInfo.pImageIndices = &imageIndex;
        VkResult present = vkQueuePresentKHR(s_queue, &presentInfo);
        if (present == VK_ERROR_OUT_OF_DATE_KHR || present == VK_SUBOPTIMAL_KHR)
            swapchainValid = false;
        else if (!check(present, "vkQueuePresentKHR"))
            break;
    }

    vkDeviceWaitIdle(s_device);
    destroySwapchainResources();
    vkDestroySwapchainKHR(s_device, s_swapchain, nullptr);
    vkDestroyFence(s_device, frameFence, nullptr);
    vkDestroySemaphore(s_device, imageAvailable, nullptr);
    vkDestroyPipeline(s_device, pipeline, nullptr);
    vkDestroyPipelineLayout(s_device, pipelineLayout, nullptr);
    vkDestroyDescriptorPool(s_device, descriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(s_device, setLayout, nullptr);
    vkDestroySampler(s_device, sampler, nullptr);
    vkDestroyImageView(s_device, textureView, nullptr);
    ris_ktxVulkanTexture_Destruct(&vkTexture, s_device, nullptr);
    vkDestroyCommandPool(s_device, commandPool, nullptr);
    vkDestroyRenderPass(s_device, s_renderPass, nullptr);
    vkDestroyDevice(s_device, nullptr);
    SDL_Vulkan_DestroySurface(s_instance, s_surface, nullptr);
    vkDestroyInstance(s_instance, nullptr);
    SDL_DestroyWindow(s_window);
    SDL_Quit();
    return 0;
}

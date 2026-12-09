// examples/sdl3_vulkan/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_VkUpload and draws it on a fullscreen quad (Vulkan 1.0).
// Usage: sdl3_vulkan [file.ktx2]
// Enables VK_LAYER_KHRONOS_validation when it is installed.

#include "vulkan.hpp"
#include "ris_ktx.hpp"
#include <SDL3/SDL.h>
#include <cstdio>

/**
 * @brief Open a window, load the .ktx2 from argv[1] (or the default asset) and draw it until the window is closed.
 */
int main(int argc, char** argv)
{
	const char* path = argc > 1 ? argv[1] : RIS_KTX2_EXAMPLE_ASSET;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	VulkanApp vk = {};
	if (!vulkan_Init(&vk, "ris_ktx2 - SDL3 Vulkan", 800, 600))
	{
		SDL_Quit();
		return 1;
	}

	// Load the texture and transcode Basis Universal data to plain RGBA8, which every Vulkan driver can sample.
	ktxTexture2* ktx = nullptr;
	KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
	if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
		result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);

	// libktx resolves its Vulkan functions through vkGetInstanceProcAddr (volk's, loaded from SDL in vulkan_Init).
	ktxVulkanTexture vkTexture = {};
	if (result == KTX_SUCCESS)
	{
		ktxVulkanFunctions functions = {};
		functions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
		ktxVulkanDeviceInfo* vdi = ris_ktxVulkanDeviceInfo_CreateEx(vk.instance, vk.physicalDevice, vk.device, vk.queue,
		                                                            vk.commandPool, nullptr, &functions);
		result = vdi != nullptr ? ris_ktxTexture2_VkUpload(ktx, vdi, &vkTexture) : KTX_LIBRARY_NOT_LINKED;
		ris_ktxVulkanDeviceInfo_Destroy(vdi);
	}
	if (result != KTX_SUCCESS)
	{
		std::fprintf(stderr, "Loading '%s' failed: %s\n", path, ris_ktxErrorString(result));
		if (ktx) ris_ktxTexture2_Destroy(ktx);
		vulkan_Shutdown(&vk);
		SDL_Quit();
		return 1;
	}
	std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
	            ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
	ris_ktxTexture2_Destroy(ktx);

	if (!vulkan_SetTexture(&vk, &vkTexture))
	{
		ris_ktxVulkanTexture_Destruct(&vkTexture, vk.device, nullptr);
		vulkan_Shutdown(&vk);
		SDL_Quit();
		return 1;
	}

	bool running = true;
	while (running)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_QUIT) running = false;
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
			if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) vulkan_InvalidateSwapchain(&vk);
		}
		if (!vulkan_DrawFrame(&vk))
			break;
	}

	ris_ktxVulkanTexture_Destruct(&vkTexture, vk.device, nullptr);
	vulkan_Shutdown(&vk);
	SDL_Quit();
	return 0;
}

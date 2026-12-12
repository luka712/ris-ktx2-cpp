// examples/sdl3_webgpu/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_WGPUUpload (Dawn) and draws it on a fullscreen quad.
// Usage: sdl3_webgpu [file.ktx2]

#include "webgpu.hpp"
#include "ris_ktxWGPU.hpp"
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

	WebGPUApp wgpu = {};
	if (!webgpu_Init(&wgpu, "ris_ktx2 - SDL3 WebGPU (Dawn)", 800, 600))
	{
		SDL_Quit();
		return 1;
	}

	// Load the texture and transcode Basis Universal data to plain RGBA8, which every WebGPU device supports.
	ktxTexture2* ktx = nullptr;
	KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
	if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
		result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);
	if (result == KTX_SUCCESS)
		result = ris_ktxLoadWGPU(wgpuGetProcAddress);

	WGPUTexture texture = nullptr;
	if (result == KTX_SUCCESS)
		result = ris_ktxTexture2_WGPUUpload(ktx, wgpu.device, wgpu.queue, 0, &texture);
	if (result != KTX_SUCCESS)
	{
		std::fprintf(stderr, "Loading '%s' failed: %s\n", path, ris_ktxErrorString(result));
		if (ktx) ris_ktxTexture2_Destroy(ktx);
		webgpu_Shutdown(&wgpu);
		SDL_Quit();
		return 1;
	}
	std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
	            ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
	ris_ktxTexture2_Destroy(ktx);

	if (!webgpu_SetTexture(&wgpu, texture)) // takes ownership of texture
	{
		webgpu_Shutdown(&wgpu);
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
			if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) webgpu_ConfigureSurface(&wgpu);
		}
		webgpu_DrawFrame(&wgpu);
	}

	webgpu_Shutdown(&wgpu);
	SDL_Quit();
	return 0;
}

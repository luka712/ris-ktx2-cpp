// examples/sdl3_webgpu/webgpu.hpp
// SDL3 window + Dawn WebGPU instance/device/surface, and a fullscreen-quad pipeline for a WGPUTexture.
#pragma once

// Dawn's webgpu.h first: it has the same include guard as vendor/webgpu/webgpu.h.
#include <dawn/webgpu.h>
#include <SDL3/SDL.h>

struct WebGPUApp
{
	SDL_Window* window = nullptr;
	WGPUInstance instance = nullptr;
	WGPUSurface surface = nullptr;
	WGPUAdapter adapter = nullptr;
	WGPUDevice device = nullptr;
	WGPUQueue queue = nullptr;
	WGPUTextureFormat surfaceFormat = WGPUTextureFormat_Undefined;

	WGPUTexture texture = nullptr; // owned after webgpu_SetTexture()
	WGPUTextureView textureView = nullptr;
	WGPUSampler sampler = nullptr;
	WGPUShaderModule shader = nullptr;
	WGPURenderPipeline pipeline = nullptr;
	WGPUBindGroup bindGroup = nullptr;
};

/**
 * @brief Create an SDL window with a Dawn instance, surface, adapter, device and queue.
 * @param app   Filled on success; destroy with webgpu_Shutdown().
 * @param title Window title.
 * @param width Initial window width in pixels.
 * @param height Initial window height in pixels.
 * @return true on success.
 */
bool webgpu_Init(WebGPUApp* app, const char* title, int width, int height);

/**
 * @brief Destroy all WebGPU and SDL resources owned by @p app, including a texture taken by SetTexture.
 *        Safe on a partially initialized app.
 */
void webgpu_Shutdown(WebGPUApp* app);

/**
 * @brief Build sampler, texture view, pipeline and bind group for an uploaded texture.
 * @param app     Initialized app (device and surface format must exist).
 * @param texture Result of ris_ktxTexture2_WGPUUpload(); ownership transfers to @p app.
 * @return true on success.
 */
bool webgpu_SetTexture(WebGPUApp* app, WGPUTexture texture);

/**
 * @brief Reconfigure the surface for the window's current pixel size (e.g. after resize).
 */
void webgpu_ConfigureSurface(WebGPUApp* app);

/**
 * @brief Acquire the surface texture, draw the bound texture on a fullscreen quad, and present.
 */
void webgpu_DrawFrame(WebGPUApp* app);

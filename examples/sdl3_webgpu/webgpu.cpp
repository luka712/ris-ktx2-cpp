// examples/sdl3_webgpu/webgpu.cpp

#include "webgpu.hpp"
#include <SDL3/SDL_metal.h>
#include <cstdio>
#include <cstring>

// Fullscreen quad from vertex_index (two triangles, no vertex buffer).
static const char* s_shader = R"(
@group(0) @binding(0) var uSampler: sampler;
@group(0) @binding(1) var uTexture: texture_2d<f32>;

struct VertexOut {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
};

@vertex
fn vs_main(@builtin(vertex_index) i: u32) -> VertexOut {
    var p = array<vec2f, 6>(vec2f(-1, -1), vec2f(1, -1), vec2f(1, 1), vec2f(-1, -1), vec2f(1, 1), vec2f(-1, 1));
    var out: VertexOut;
    out.position = vec4f(p[i], 0.0, 1.0);
    out.uv = p[i] * vec2f(0.5, -0.5) + 0.5; // KTX2 rows start at the top
    return out;
}

@fragment
fn fs_main(in: VertexOut) -> @location(0) vec4f {
    return textureSample(uTexture, uSampler, in.uv);
}
)";

/**
 * @brief Make a WGPUStringView from a null-terminated string.
 */
static WGPUStringView str(const char* s)
{
	WGPUStringView view = {};
	view.data = s;
	view.length = WGPU_STRLEN;
	return view;
}

/**
 * @brief Request-adapter callback: stores the adapter in userdata1 and sets the bool in userdata2.
 */
static void onAdapter(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void* userdata1, void* userdata2)
{
	if (status != WGPURequestAdapterStatus_Success)
		std::fprintf(stderr, "RequestAdapter failed: %.*s\n", static_cast<int>(message.length), message.data);
	*static_cast<WGPUAdapter*>(userdata1) = adapter;
	*static_cast<bool*>(userdata2) = true;
}

/**
 * @brief Request-device callback: stores the device in userdata1 and sets the bool in userdata2.
 */
static void onDevice(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void* userdata1, void* userdata2)
{
	if (status != WGPURequestDeviceStatus_Success)
		std::fprintf(stderr, "RequestDevice failed: %.*s\n", static_cast<int>(message.length), message.data);
	*static_cast<WGPUDevice*>(userdata1) = device;
	*static_cast<bool*>(userdata2) = true;
}

/**
 * @brief Uncaptured device error callback: prints the error.
 */
static void onDeviceError(WGPUDevice const* device, WGPUErrorType type, WGPUStringView message, void* userdata1, void* userdata2)
{
	std::fprintf(stderr, "WebGPU error %d: %.*s\n", static_cast<int>(type), static_cast<int>(message.length), message.data);
}

/**
 * @brief Device-lost callback: prints the reason unless the device was destroyed on purpose.
 */
static void onDeviceLost(WGPUDevice const* device, WGPUDeviceLostReason reason, WGPUStringView message, void* userdata1, void* userdata2)
{
	if (reason != WGPUDeviceLostReason_Destroyed && reason != WGPUDeviceLostReason_CallbackCancelled)
		std::fprintf(stderr, "WebGPU device lost: %.*s\n", static_cast<int>(message.length), message.data);
}

/**
 * @brief Create a WebGPU surface for the SDL window (X11, Wayland, Windows or macOS).
 */
static WGPUSurface createSurface(WGPUInstance instance, SDL_Window* window)
{
	SDL_PropertiesID props = SDL_GetWindowProperties(window);
	WGPUSurfaceDescriptor descriptor = WGPU_SURFACE_DESCRIPTOR_INIT;
#if defined(_WIN32)
	WGPUSurfaceSourceWindowsHWND source = WGPU_SURFACE_SOURCE_WINDOWS_HWND_INIT;
	source.hinstance = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, nullptr);
	source.hwnd = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
	descriptor.nextInChain = &source.chain;
	return wgpuInstanceCreateSurface(instance, &descriptor);
#elif defined(__APPLE__)
	// The Metal view is released with the window.
	WGPUSurfaceSourceMetalLayer source = WGPU_SURFACE_SOURCE_METAL_LAYER_INIT;
	source.layer = SDL_Metal_GetLayer(SDL_Metal_CreateView(window));
	descriptor.nextInChain = &source.chain;
	return wgpuInstanceCreateSurface(instance, &descriptor);
#else
	if (std::strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0)
	{
		WGPUSurfaceSourceWaylandSurface source = WGPU_SURFACE_SOURCE_WAYLAND_SURFACE_INIT;
		source.display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
		source.surface = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
		descriptor.nextInChain = &source.chain;
		return wgpuInstanceCreateSurface(instance, &descriptor);
	}
	if (std::strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0)
	{
		WGPUSurfaceSourceXlibWindow source = WGPU_SURFACE_SOURCE_XLIB_WINDOW_INIT;
		source.display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
		source.window = static_cast<uint64_t>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
		descriptor.nextInChain = &source.chain;
		return wgpuInstanceCreateSurface(instance, &descriptor);
	}
	return nullptr;
#endif
}

/**
 * @brief Release sampler, view, pipeline and bind group (and the owned uploaded texture).
 */
static void destroyTextureResources(WebGPUApp* app)
{
	if (app->bindGroup != nullptr)
	{
		wgpuBindGroupRelease(app->bindGroup);
		app->bindGroup = nullptr;
	}
	if (app->pipeline != nullptr)
	{
		wgpuRenderPipelineRelease(app->pipeline);
		app->pipeline = nullptr;
	}
	if (app->shader != nullptr)
	{
		wgpuShaderModuleRelease(app->shader);
		app->shader = nullptr;
	}
	if (app->sampler != nullptr)
	{
		wgpuSamplerRelease(app->sampler);
		app->sampler = nullptr;
	}
	if (app->textureView != nullptr)
	{
		wgpuTextureViewRelease(app->textureView);
		app->textureView = nullptr;
	}
	if (app->texture != nullptr)
	{
		wgpuTextureRelease(app->texture);
		app->texture = nullptr;
	}
}

void webgpu_ConfigureSurface(WebGPUApp* app)
{
	if (app == nullptr || app->surface == nullptr || app->device == nullptr || app->window == nullptr) return;

	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(app->window, &width, &height);
	WGPUSurfaceConfiguration config = WGPU_SURFACE_CONFIGURATION_INIT;
	config.device = app->device;
	config.format = app->surfaceFormat;
	config.usage = WGPUTextureUsage_RenderAttachment;
	config.width = static_cast<uint32_t>(width);
	config.height = static_cast<uint32_t>(height);
	config.presentMode = WGPUPresentMode_Fifo;
	wgpuSurfaceConfigure(app->surface, &config);
}

bool webgpu_Init(WebGPUApp* app, const char* title, int width, int height)
{
	if (app == nullptr) return false;

	SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
#ifdef __APPLE__
	flags |= SDL_WINDOW_METAL;
#endif
	app->window = SDL_CreateWindow(title, width, height, flags);
	if (app->window == nullptr)
	{
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		return false;
	}

	// Instance, surface, adapter and device. Callbacks fire from wgpuInstanceProcessEvents.
	app->instance = wgpuCreateInstance(nullptr);
	app->surface = app->instance ? createSurface(app->instance, app->window) : nullptr;
	if (app->surface == nullptr)
	{
		std::fprintf(stderr, "Creating the WebGPU instance or surface failed (video driver '%s')\n", SDL_GetCurrentVideoDriver());
		webgpu_Shutdown(app);
		return false;
	}

	bool done = false;
	WGPURequestAdapterOptions adapterOptions = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
	adapterOptions.compatibleSurface = app->surface;
	WGPURequestAdapterCallbackInfo adapterCallback = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
	adapterCallback.mode = WGPUCallbackMode_AllowProcessEvents;
	adapterCallback.callback = onAdapter;
	adapterCallback.userdata1 = &app->adapter;
	adapterCallback.userdata2 = &done;
	wgpuInstanceRequestAdapter(app->instance, &adapterOptions, adapterCallback);
	while (!done) wgpuInstanceProcessEvents(app->instance);

	if (app->adapter)
	{
		done = false;
		WGPUDeviceDescriptor deviceDescriptor = WGPU_DEVICE_DESCRIPTOR_INIT;
		deviceDescriptor.uncapturedErrorCallbackInfo.callback = onDeviceError;
		deviceDescriptor.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowProcessEvents;
		deviceDescriptor.deviceLostCallbackInfo.callback = onDeviceLost;
		WGPURequestDeviceCallbackInfo deviceCallback = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
		deviceCallback.mode = WGPUCallbackMode_AllowProcessEvents;
		deviceCallback.callback = onDevice;
		deviceCallback.userdata1 = &app->device;
		deviceCallback.userdata2 = &done;
		wgpuAdapterRequestDevice(app->adapter, &deviceDescriptor, deviceCallback);
		while (!done) wgpuInstanceProcessEvents(app->instance);
	}
	if (app->device == nullptr)
	{
		webgpu_Shutdown(app);
		return false;
	}
	app->queue = wgpuDeviceGetQueue(app->device);

	WGPUSurfaceCapabilities capabilities = WGPU_SURFACE_CAPABILITIES_INIT;
	wgpuSurfaceGetCapabilities(app->surface, app->adapter, &capabilities);
	app->surfaceFormat = capabilities.formats[0];
	wgpuSurfaceCapabilitiesFreeMembers(capabilities);
	webgpu_ConfigureSurface(app);
	return true;
}

void webgpu_Shutdown(WebGPUApp* app)
{
	if (app == nullptr) return;

	destroyTextureResources(app);

	if (app->queue != nullptr)
	{
		wgpuQueueRelease(app->queue);
		app->queue = nullptr;
	}
	if (app->device != nullptr)
	{
		wgpuDeviceRelease(app->device);
		app->device = nullptr;
	}
	if (app->adapter != nullptr)
	{
		wgpuAdapterRelease(app->adapter);
		app->adapter = nullptr;
	}
	if (app->surface != nullptr)
	{
		wgpuSurfaceRelease(app->surface);
		app->surface = nullptr;
	}
	if (app->instance != nullptr)
	{
		wgpuInstanceRelease(app->instance);
		app->instance = nullptr;
	}
	if (app->window != nullptr)
	{
		SDL_DestroyWindow(app->window);
		app->window = nullptr;
	}
	app->surfaceFormat = WGPUTextureFormat_Undefined;
}

bool webgpu_SetTexture(WebGPUApp* app, WGPUTexture texture)
{
	if (app == nullptr || texture == nullptr || app->device == nullptr) return false;

	destroyTextureResources(app);
	app->texture = texture;

	app->textureView = wgpuTextureCreateView(texture, nullptr);

	WGPUSamplerDescriptor samplerDescriptor = WGPU_SAMPLER_DESCRIPTOR_INIT;
	samplerDescriptor.magFilter = WGPUFilterMode_Linear;
	samplerDescriptor.minFilter = WGPUFilterMode_Linear;
	app->sampler = wgpuDeviceCreateSampler(app->device, &samplerDescriptor);

	WGPUShaderSourceWGSL wgsl = WGPU_SHADER_SOURCE_WGSL_INIT;
	wgsl.code = str(s_shader);
	WGPUShaderModuleDescriptor shaderDescriptor = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
	shaderDescriptor.nextInChain = &wgsl.chain;
	app->shader = wgpuDeviceCreateShaderModule(app->device, &shaderDescriptor);

	WGPUColorTargetState colorTarget = WGPU_COLOR_TARGET_STATE_INIT;
	colorTarget.format = app->surfaceFormat;
	WGPUFragmentState fragment = WGPU_FRAGMENT_STATE_INIT;
	fragment.module = app->shader;
	fragment.entryPoint = str("fs_main");
	fragment.targetCount = 1;
	fragment.targets = &colorTarget;
	WGPURenderPipelineDescriptor pipelineDescriptor = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
	pipelineDescriptor.vertex.module = app->shader;
	pipelineDescriptor.vertex.entryPoint = str("vs_main");
	pipelineDescriptor.fragment = &fragment;
	app->pipeline = wgpuDeviceCreateRenderPipeline(app->device, &pipelineDescriptor);

	WGPUBindGroupEntry entries[2] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
	entries[0].binding = 0;
	entries[0].sampler = app->sampler;
	entries[1].binding = 1;
	entries[1].textureView = app->textureView;
	WGPUBindGroupLayout bindGroupLayout = wgpuRenderPipelineGetBindGroupLayout(app->pipeline, 0);
	WGPUBindGroupDescriptor bindGroupDescriptor = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
	bindGroupDescriptor.layout = bindGroupLayout;
	bindGroupDescriptor.entryCount = 2;
	bindGroupDescriptor.entries = entries;
	app->bindGroup = wgpuDeviceCreateBindGroup(app->device, &bindGroupDescriptor);
	wgpuBindGroupLayoutRelease(bindGroupLayout);

	if (app->textureView == nullptr || app->sampler == nullptr || app->shader == nullptr ||
	    app->pipeline == nullptr || app->bindGroup == nullptr)
	{
		destroyTextureResources(app);
		return false;
	}
	return true;
}

void webgpu_DrawFrame(WebGPUApp* app)
{
	if (app == nullptr || app->pipeline == nullptr) return;

	WGPUSurfaceTexture surfaceTexture = WGPU_SURFACE_TEXTURE_INIT;
	wgpuSurfaceGetCurrentTexture(app->surface, &surfaceTexture);
	if (surfaceTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
	    surfaceTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal)
	{
		if (surfaceTexture.texture) wgpuTextureRelease(surfaceTexture.texture);
		webgpu_ConfigureSurface(app);
		return;
	}
	WGPUTextureView frameView = wgpuTextureCreateView(surfaceTexture.texture, nullptr);

	WGPURenderPassColorAttachment colorAttachment = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
	colorAttachment.view = frameView;
	colorAttachment.loadOp = WGPULoadOp_Clear;
	colorAttachment.storeOp = WGPUStoreOp_Store;
	colorAttachment.clearValue = {0.1, 0.1, 0.1, 1.0};
	WGPURenderPassDescriptor passDescriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
	passDescriptor.colorAttachmentCount = 1;
	passDescriptor.colorAttachments = &colorAttachment;

	WGPUCommandEncoder encoder = wgpuDeviceCreateCommandEncoder(app->device, nullptr);
	WGPURenderPassEncoder pass = wgpuCommandEncoderBeginRenderPass(encoder, &passDescriptor);
	wgpuRenderPassEncoderSetPipeline(pass, app->pipeline);
	wgpuRenderPassEncoderSetBindGroup(pass, 0, app->bindGroup, 0, nullptr);
	wgpuRenderPassEncoderDraw(pass, 6, 1, 0, 0);
	wgpuRenderPassEncoderEnd(pass);
	wgpuRenderPassEncoderRelease(pass);
	WGPUCommandBuffer commands = wgpuCommandEncoderFinish(encoder, nullptr);
	wgpuQueueSubmit(app->queue, 1, &commands);
	wgpuCommandBufferRelease(commands);
	wgpuCommandEncoderRelease(encoder);

	wgpuSurfacePresent(app->surface);
	wgpuTextureViewRelease(frameView);
	wgpuTextureRelease(surfaceTexture.texture);
	wgpuInstanceProcessEvents(app->instance);
}

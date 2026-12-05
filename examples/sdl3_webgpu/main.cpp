// examples/sdl3_webgpu/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_WGPUUpload (Dawn) and draws it on a fullscreen quad.
// Usage: sdl3_webgpu [file.ktx2]

// Dawn's webgpu.h first: it has the same include guard, so the vendored vendor/webgpu/webgpu.h that
// ris_ktxWebGPU.hpp includes is skipped and the example only sees Dawn's declarations.
#include <dawn/webgpu.h>
#include "ris_ktxWebGPU.hpp"
#include "ris_ktx.hpp"
#include <SDL3/SDL.h>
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
 * @note AI-generated documentation.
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
 * @note AI-generated documentation.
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
 * @note AI-generated documentation.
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
 * @note AI-generated documentation.
 */
static void onDeviceError(WGPUDevice const* device, WGPUErrorType type, WGPUStringView message, void* userdata1, void* userdata2)
{
    std::fprintf(stderr, "WebGPU error %d: %.*s\n", static_cast<int>(type), static_cast<int>(message.length), message.data);
}

/**
 * @brief Device-lost callback: prints the reason unless the device was destroyed on purpose.
 * @note AI-generated documentation.
 */
static void onDeviceLost(WGPUDevice const* device, WGPUDeviceLostReason reason, WGPUStringView message, void* userdata1, void* userdata2)
{
    if (reason != WGPUDeviceLostReason_Destroyed && reason != WGPUDeviceLostReason_CallbackCancelled)
        std::fprintf(stderr, "WebGPU device lost: %.*s\n", static_cast<int>(message.length), message.data);
}

/**
 * @brief Create a WebGPU surface for the SDL window (X11, Wayland, Windows or macOS).
 * @return The surface, or nullptr if the platform or video driver is not supported.
 * @note AI-generated documentation.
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
 * @brief Configure the surface for the window's current pixel size.
 * @note AI-generated documentation.
 */
static void configureSurface(WGPUSurface surface, WGPUDevice device, WGPUTextureFormat format, SDL_Window* window)
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    WGPUSurfaceConfiguration config = WGPU_SURFACE_CONFIGURATION_INIT;
    config.device = device;
    config.format = format;
    config.usage = WGPUTextureUsage_RenderAttachment;
    config.width = static_cast<uint32_t>(width);
    config.height = static_cast<uint32_t>(height);
    config.presentMode = WGPUPresentMode_Fifo;
    wgpuSurfaceConfigure(surface, &config);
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
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
#ifdef __APPLE__
    flags |= SDL_WINDOW_METAL;
#endif
    SDL_Window* window = SDL_CreateWindow("ris_ktx2 - SDL3 WebGPU (Dawn)", 800, 600, flags);
    if (window == nullptr)
    {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Instance, surface, adapter and device. Callbacks fire from wgpuInstanceProcessEvents.
    WGPUInstance instance = wgpuCreateInstance(nullptr);
    WGPUSurface surface = instance ? createSurface(instance, window) : nullptr;
    if (surface == nullptr)
    {
        std::fprintf(stderr, "Creating the WebGPU instance or surface failed (video driver '%s')\n", SDL_GetCurrentVideoDriver());
        if (instance) wgpuInstanceRelease(instance);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    WGPUAdapter adapter = nullptr;
    bool done = false;
    WGPURequestAdapterOptions adapterOptions = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
    adapterOptions.compatibleSurface = surface;
    WGPURequestAdapterCallbackInfo adapterCallback = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
    adapterCallback.mode = WGPUCallbackMode_AllowProcessEvents;
    adapterCallback.callback = onAdapter;
    adapterCallback.userdata1 = &adapter;
    adapterCallback.userdata2 = &done;
    wgpuInstanceRequestAdapter(instance, &adapterOptions, adapterCallback);
    while (!done) wgpuInstanceProcessEvents(instance);

    WGPUDevice device = nullptr;
    if (adapter)
    {
        done = false;
        WGPUDeviceDescriptor deviceDescriptor = WGPU_DEVICE_DESCRIPTOR_INIT;
        deviceDescriptor.uncapturedErrorCallbackInfo.callback = onDeviceError;
        deviceDescriptor.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowProcessEvents;
        deviceDescriptor.deviceLostCallbackInfo.callback = onDeviceLost;
        WGPURequestDeviceCallbackInfo deviceCallback = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
        deviceCallback.mode = WGPUCallbackMode_AllowProcessEvents;
        deviceCallback.callback = onDevice;
        deviceCallback.userdata1 = &device;
        deviceCallback.userdata2 = &done;
        wgpuAdapterRequestDevice(adapter, &deviceDescriptor, deviceCallback);
        while (!done) wgpuInstanceProcessEvents(instance);
    }
    if (device == nullptr)
    {
        if (adapter) wgpuAdapterRelease(adapter);
        wgpuSurfaceRelease(surface);
        wgpuInstanceRelease(instance);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    WGPUQueue queue = wgpuDeviceGetQueue(device);

    WGPUSurfaceCapabilities capabilities = WGPU_SURFACE_CAPABILITIES_INIT;
    wgpuSurfaceGetCapabilities(surface, adapter, &capabilities);
    WGPUTextureFormat surfaceFormat = capabilities.formats[0];
    wgpuSurfaceCapabilitiesFreeMembers(capabilities);
    configureSurface(surface, device, surfaceFormat, window);

    // Load the texture and transcode Basis Universal data to plain RGBA8, which every WebGPU device supports.
    ktxTexture2* ktx = nullptr;
    KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
    if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
        result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);
    if (result == KTX_SUCCESS)
        result = ris_ktxLoadWebGPU(wgpuGetProcAddress);
    WGPUTexture texture = nullptr;
    if (result == KTX_SUCCESS)
        result = ris_ktxTexture2_WGPUUpload(ktx, device, queue, 0, &texture);
    if (result != KTX_SUCCESS)
    {
        std::fprintf(stderr, "Loading '%s' failed: %s\n", path, ris_ktxErrorString(result));
        if (ktx) ris_ktxTexture2_Destroy(ktx);
        wgpuQueueRelease(queue);
        wgpuDeviceRelease(device);
        wgpuAdapterRelease(adapter);
        wgpuSurfaceRelease(surface);
        wgpuInstanceRelease(instance);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
                ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
    ris_ktxTexture2_Destroy(ktx);
    WGPUTextureView textureView = wgpuTextureCreateView(texture, nullptr);

    WGPUSamplerDescriptor samplerDescriptor = WGPU_SAMPLER_DESCRIPTOR_INIT;
    samplerDescriptor.magFilter = WGPUFilterMode_Linear;
    samplerDescriptor.minFilter = WGPUFilterMode_Linear;
    WGPUSampler sampler = wgpuDeviceCreateSampler(device, &samplerDescriptor);

    // Pipeline with an automatic layout, and its bind group.
    WGPUShaderSourceWGSL wgsl = WGPU_SHADER_SOURCE_WGSL_INIT;
    wgsl.code = str(s_shader);
    WGPUShaderModuleDescriptor shaderDescriptor = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    shaderDescriptor.nextInChain = &wgsl.chain;
    WGPUShaderModule shader = wgpuDeviceCreateShaderModule(device, &shaderDescriptor);

    WGPUColorTargetState colorTarget = WGPU_COLOR_TARGET_STATE_INIT;
    colorTarget.format = surfaceFormat;
    WGPUFragmentState fragment = WGPU_FRAGMENT_STATE_INIT;
    fragment.module = shader;
    fragment.entryPoint = str("fs_main");
    fragment.targetCount = 1;
    fragment.targets = &colorTarget;
    WGPURenderPipelineDescriptor pipelineDescriptor = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    pipelineDescriptor.vertex.module = shader;
    pipelineDescriptor.vertex.entryPoint = str("vs_main");
    pipelineDescriptor.fragment = &fragment;
    WGPURenderPipeline pipeline = wgpuDeviceCreateRenderPipeline(device, &pipelineDescriptor);

    WGPUBindGroupEntry entries[2] = { WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT };
    entries[0].binding = 0;
    entries[0].sampler = sampler;
    entries[1].binding = 1;
    entries[1].textureView = textureView;
    WGPUBindGroupLayout bindGroupLayout = wgpuRenderPipelineGetBindGroupLayout(pipeline, 0);
    WGPUBindGroupDescriptor bindGroupDescriptor = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bindGroupDescriptor.layout = bindGroupLayout;
    bindGroupDescriptor.entryCount = 2;
    bindGroupDescriptor.entries = entries;
    WGPUBindGroup bindGroup = wgpuDeviceCreateBindGroup(device, &bindGroupDescriptor);
    wgpuBindGroupLayoutRelease(bindGroupLayout);

    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
            if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) configureSurface(surface, device, surfaceFormat, window);
        }

        WGPUSurfaceTexture surfaceTexture = WGPU_SURFACE_TEXTURE_INIT;
        wgpuSurfaceGetCurrentTexture(surface, &surfaceTexture);
        if (surfaceTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
            surfaceTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal)
        {
            if (surfaceTexture.texture) wgpuTextureRelease(surfaceTexture.texture);
            configureSurface(surface, device, surfaceFormat, window);
            continue;
        }
        WGPUTextureView frameView = wgpuTextureCreateView(surfaceTexture.texture, nullptr);

        WGPURenderPassColorAttachment colorAttachment = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
        colorAttachment.view = frameView;
        colorAttachment.loadOp = WGPULoadOp_Clear;
        colorAttachment.storeOp = WGPUStoreOp_Store;
        colorAttachment.clearValue = { 0.1, 0.1, 0.1, 1.0 };
        WGPURenderPassDescriptor passDescriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        passDescriptor.colorAttachmentCount = 1;
        passDescriptor.colorAttachments = &colorAttachment;

        WGPUCommandEncoder encoder = wgpuDeviceCreateCommandEncoder(device, nullptr);
        WGPURenderPassEncoder pass = wgpuCommandEncoderBeginRenderPass(encoder, &passDescriptor);
        wgpuRenderPassEncoderSetPipeline(pass, pipeline);
        wgpuRenderPassEncoderSetBindGroup(pass, 0, bindGroup, 0, nullptr);
        wgpuRenderPassEncoderDraw(pass, 6, 1, 0, 0);
        wgpuRenderPassEncoderEnd(pass);
        wgpuRenderPassEncoderRelease(pass);
        WGPUCommandBuffer commands = wgpuCommandEncoderFinish(encoder, nullptr);
        wgpuQueueSubmit(queue, 1, &commands);
        wgpuCommandBufferRelease(commands);
        wgpuCommandEncoderRelease(encoder);

        wgpuSurfacePresent(surface);
        wgpuTextureViewRelease(frameView);
        wgpuTextureRelease(surfaceTexture.texture);
        wgpuInstanceProcessEvents(instance);
    }

    wgpuBindGroupRelease(bindGroup);
    wgpuRenderPipelineRelease(pipeline);
    wgpuShaderModuleRelease(shader);
    wgpuSamplerRelease(sampler);
    wgpuTextureViewRelease(textureView);
    wgpuTextureRelease(texture);
    wgpuQueueRelease(queue);
    wgpuDeviceRelease(device);
    wgpuAdapterRelease(adapter);
    wgpuSurfaceRelease(surface);
    wgpuInstanceRelease(instance);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

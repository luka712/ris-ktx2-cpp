/**
 * @file embind.cpp
 * @brief Emscripten Embind bindings exposing the ris_ktx2 C++ API to JavaScript and TypeScript.
 *
 * Vulkan is omitted on WebAssembly; WebGL upload is exposed as Ktx2Texture.glUpload() and
 * WebGPU upload (via emdawnwebgpu) as Ktx2Texture.wgpuUpload().
 *
 * @note AI-generated documentation.
 */

#include <emscripten/bind.h>
#include <emscripten/em_js.h>
#include <emscripten/val.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <ris-ktx2/ris_ktx2.hpp>
#include <ris-ktx2/wgpu.hpp>

namespace ris_ktx2_wasm
{

/**
 * @brief Result returned by Ktx2Texture::GetImageOffset() in JavaScript/TypeScript.
 * @note AI-generated documentation.
 */
struct ImageOffsetResult
{
    /** Error code returned by libktx. */
    ris_ktx2::KtxErrorCode error;
    /** Byte offset of the requested image within the texture data buffer. */
    size_t offset;
};

static emscripten::val makeUint8ArrayCopy(const uint8_t* data, size_t size)
{
    emscripten::val uint8ArrayCtor = emscripten::val::global("Uint8Array");
    if (data == nullptr || size == 0)
    {
        return uint8ArrayCtor.new_(0);
    }
    return uint8ArrayCtor.new_(emscripten::typed_memory_view(size, data));
}

// ---------------------------------------------------------------------------
// TextureCreateInfo property helpers
// ---------------------------------------------------------------------------

static uint32_t getCreateInfoVkFormat(const ris_ktx2::TextureCreateInfo& info)
{
    return static_cast<uint32_t>(info.vk_format);
}

static void setCreateInfoVkFormat(ris_ktx2::TextureCreateInfo& info, uint32_t vkFormat)
{
    info.vk_format = static_cast<VkFormat>(vkFormat);
}

static bool getCreateInfoIsCubemap(const ris_ktx2::TextureCreateInfo& info)
{
    return info.num_faces == 6;
}

static void setCreateInfoIsCubemap(ris_ktx2::TextureCreateInfo& info, bool value)
{
    info.num_faces = value ? 6 : (info.num_faces == 6 ? 1 : info.num_faces);
}

// ---------------------------------------------------------------------------
// AstcParams property helpers
// ---------------------------------------------------------------------------

static std::string getAstcInputSwizzle(const ris_ktx2::AstcParams& params)
{
    return std::string(params.input_swizzle, 4);
}

static void setAstcInputSwizzle(ris_ktx2::AstcParams& params, const std::string& swizzle)
{
    std::memset(params.input_swizzle, 0, sizeof(params.input_swizzle));
    const size_t len = swizzle.size() < 4 ? swizzle.size() : 4;
    if (len > 0)
    {
        std::memcpy(params.input_swizzle, swizzle.data(), len);
    }
}

// ---------------------------------------------------------------------------
// BasisParams property helpers
// ---------------------------------------------------------------------------

static uint32_t getBasisUastcFlags(const ris_ktx2::BasisParams& params)
{
    return static_cast<uint32_t>(params.uastc_flags);
}

static void setBasisUastcFlags(ris_ktx2::BasisParams& params, uint32_t flags)
{
    params.uastc_flags = static_cast<ris_ktx2::UastcFlags>(flags);
}

static std::string getBasisInputSwizzle(const ris_ktx2::BasisParams& params)
{
    size_t len = 0;
    while (len < 4 && params.input_swizzle[len] != '\0')
    {
        ++len;
    }
    return std::string(params.input_swizzle, len);
}

static void setBasisInputSwizzle(ris_ktx2::BasisParams& params, const std::string& swizzle)
{
    std::memset(params.input_swizzle, 0, sizeof(params.input_swizzle));
    const size_t len = swizzle.size() < 4 ? swizzle.size() : 4;
    if (len > 0)
    {
        std::memcpy(params.input_swizzle, swizzle.data(), len);
    }
}

// ---------------------------------------------------------------------------
// Ktx2Texture factory & method helpers
// ---------------------------------------------------------------------------

static std::shared_ptr<ris_ktx2::Ktx2Texture> createTextureDefault(
    const ris_ktx2::TextureCreateInfo& createInfo)
{
    return std::make_shared<ris_ktx2::Ktx2Texture>(
        createInfo,
        ris_ktx2::TextureCreateStorage::AllocStorage);
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> createTextureWithStorage(
    const ris_ktx2::TextureCreateInfo& createInfo,
    ris_ktx2::TextureCreateStorage storageAllocation)
{
    return std::make_shared<ris_ktx2::Ktx2Texture>(createInfo, storageAllocation);
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> createFromMemoryWithFlags(
    emscripten::val bytes,
    uint32_t createFlags)
{
    const ris_ktx2::TextureCreateFlags flags = static_cast<ris_ktx2::TextureCreateFlags>(createFlags);
    const bool loadsImmediately =
        (createFlags & static_cast<uint32_t>(ris_ktx2::TextureCreateFlags::LoadImageData)) != 0;
    if (loadsImmediately)
    {
        std::vector<uint8_t> buffer = emscripten::vecFromJSArray<uint8_t>(bytes);
        return std::make_shared<ris_ktx2::Ktx2Texture>(buffer.data(), buffer.size(), flags);
    }

    // Deferred loading: libktx keeps a pointer to the source bytes in its ktxMemStream until
    // loadImageData() or texture destruction. Retain the buffer alongside the texture.
    auto buffer = std::make_shared<std::vector<uint8_t>>(emscripten::vecFromJSArray<uint8_t>(bytes));
    ris_ktx2::Ktx2Texture* raw = new ris_ktx2::Ktx2Texture(buffer->data(), buffer->size(), flags);
    return std::shared_ptr<ris_ktx2::Ktx2Texture>(raw, [buffer](ris_ktx2::Ktx2Texture* p) {
        delete p;
    });
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> createFromMemoryDefault(emscripten::val bytes)
{
    return createFromMemoryWithFlags(
        bytes,
        static_cast<uint32_t>(ris_ktx2::TextureCreateFlags::LoadImageData));
}

static uint32_t getTextureVkFormat(const ris_ktx2::Ktx2Texture& tex)
{
    return static_cast<uint32_t>(tex.GetVkFormat());
}

static emscripten::val getTextureData(const ris_ktx2::Ktx2Texture& tex)
{
    return makeUint8ArrayCopy(tex.GetData(), tex.GetDataSize());
}

static emscripten::val getTextureImage(
    const ris_ktx2::Ktx2Texture& tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice)
{
    size_t offset = 0;
    const ris_ktx2::KtxErrorCode err = tex.GetImageOffset(level, layer, faceSlice, &offset);
    if (err != ris_ktx2::KtxErrorCode::Success)
    {
        return emscripten::val::null();
    }
    const size_t imageSize = tex.GetImageSize(level);
    const uint8_t* data = tex.GetData();
    const size_t dataSize = tex.GetDataSize();
    if (data == nullptr || offset > dataSize || imageSize > dataSize - offset)
    {
        return emscripten::val::null();
    }
    return makeUint8ArrayCopy(data + offset, imageSize);
}

static ImageOffsetResult getTextureImageOffset(
    const ris_ktx2::Ktx2Texture& tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice)
{
    ImageOffsetResult result{ris_ktx2::KtxErrorCode::Success, 0};
    result.error = tex.GetImageOffset(level, layer, faceSlice, &result.offset);
    return result;
}

static ris_ktx2::KtxErrorCode setTextureImageFromMemory(
    ris_ktx2::Ktx2Texture& tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    emscripten::val bytes)
{
    std::vector<uint8_t> buffer = emscripten::vecFromJSArray<uint8_t>(bytes);
    return tex.SetImageFromMemory(level, layer, faceSlice, buffer.data(), buffer.size());
}

static emscripten::val writeTextureToMemory(const ris_ktx2::Ktx2Texture& tex)
{
    uint8_t* rawBytes = nullptr;
    size_t rawSize = 0;
    const ris_ktx2::KtxErrorCode err = tex.WriteToMemory(&rawBytes, &rawSize);
    if (err != ris_ktx2::KtxErrorCode::Success || rawBytes == nullptr)
    {
        if (rawBytes != nullptr)
        {
            ris_ktx2::Ktx2Texture::FreeMemory(rawBytes);
        }
        return emscripten::val::null();
    }
    emscripten::val out = makeUint8ArrayCopy(rawBytes, rawSize);
    ris_ktx2::Ktx2Texture::FreeMemory(rawBytes);
    return out;
}

static ris_ktx2::KtxErrorCode transcodeBasisDefault(
    ris_ktx2::Ktx2Texture& tex,
    ris_ktx2::TranscodeFormat fmt)
{
    return tex.TranscodeBasis(fmt, ris_ktx2::TranscodeFlags::None);
}

static ris_ktx2::KtxErrorCode transcodeBasisWithFlags(
    ris_ktx2::Ktx2Texture& tex,
    ris_ktx2::TranscodeFormat fmt,
    uint32_t transcodeFlags)
{
    return tex.TranscodeBasis(fmt, static_cast<ris_ktx2::TranscodeFlags>(transcodeFlags));
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> createTextureCopy(const ris_ktx2::Ktx2Texture& tex)
{
    std::shared_ptr<ris_ktx2::Ktx2Texture> out = std::make_shared<ris_ktx2::Ktx2Texture>();
    tex.CreateCopy(*out);
    return out;
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> convertTextureCompact(
    const ris_ktx2::Ktx2Texture& tex,
    uint32_t vkFormat)
{
    std::shared_ptr<ris_ktx2::Ktx2Texture> out = std::make_shared<ris_ktx2::Ktx2Texture>();
    tex.ConvertCompact(static_cast<VkFormat>(vkFormat), *out);
    return out;
}

static ris_ktx2::KtxErrorCode addTextureKVPairString(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key,
    const std::string& value)
{
    return tex.AddKVPairString(key.c_str(), value.c_str());
}

static ris_ktx2::KtxErrorCode addTextureKVPair(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key,
    emscripten::val bytes)
{
    std::vector<uint8_t> buffer = emscripten::vecFromJSArray<uint8_t>(bytes);
    return tex.AddKVPair(key.c_str(), static_cast<uint32_t>(buffer.size()), buffer.data());
}

static ris_ktx2::KtxErrorCode deleteTextureKVPair(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key)
{
    return tex.DeleteKVPair(key.c_str());
}

static emscripten::val findTextureValue(
    const ris_ktx2::Ktx2Texture& tex,
    const std::string& key)
{
    uint32_t valueLen = 0;
    void* valuePtr = nullptr;
    const ris_ktx2::KtxErrorCode err = tex.FindValue(key.c_str(), &valueLen, &valuePtr);
    if (err != ris_ktx2::KtxErrorCode::Success)
    {
        return emscripten::val::null();
    }
    return makeUint8ArrayCopy(static_cast<const uint8_t*>(valuePtr), static_cast<size_t>(valueLen));
}

static emscripten::val getTextureKVPair(const ris_ktx2::Ktx2Texture& tex, uint32_t index)
{
    const char* key = nullptr;
    uint32_t keyLen = 0;
    const void* value = nullptr;
    uint32_t valueLen = 0;
    const ris_ktx2::KtxErrorCode err = tex.GetKVPair(index, &key, &keyLen, &value, &valueLen);
    if (err != ris_ktx2::KtxErrorCode::Success || key == nullptr)
    {
        return emscripten::val::null();
    }
    emscripten::val obj = emscripten::val::object();
    obj.set("key", std::string(key));
    obj.set("value", makeUint8ArrayCopy(static_cast<const uint8_t*>(value), static_cast<size_t>(valueLen)));
    return obj;
}

static emscripten::val getTextureKVData(const ris_ktx2::Ktx2Texture& tex)
{
    return makeUint8ArrayCopy(tex.GetKVData(), static_cast<size_t>(tex.GetKVDataLen()));
}

static emscripten::val getTextureDfd(const ris_ktx2::Ktx2Texture& tex)
{
    const uint32_t* dfd = tex.GetDfd();
    const uint32_t dfdSize = tex.GetDfdSize();
    return makeUint8ArrayCopy(reinterpret_cast<const uint8_t*>(dfd), static_cast<size_t>(dfdSize));
}

static std::string getTextureOrientation(const ris_ktx2::Ktx2Texture& tex)
{
    ktxOrientationX x = static_cast<ktxOrientationX>(0);
    ktxOrientationY y = static_cast<ktxOrientationY>(0);
    ktxOrientationZ z = static_cast<ktxOrientationZ>(0);
    if (tex.GetOrientation(&x, &y, &z) != ris_ktx2::KtxErrorCode::Success)
    {
        return std::string();
    }
    const uint32_t dims = tex.GetNumDimensions();
    std::string out;
    if (dims >= 1 && static_cast<int>(x) != 0) out.push_back(static_cast<char>(x));
    if (dims >= 2 && static_cast<int>(y) != 0) out.push_back(static_cast<char>(y));
    if (dims >= 3 && static_cast<int>(z) != 0) out.push_back(static_cast<char>(z));
    return out;
}

static emscripten::val getTextureComponentInfo(const ris_ktx2::Ktx2Texture& tex)
{
    uint32_t numComponents = 0;
    uint32_t componentByteLength = 0;
    const ris_ktx2::KtxErrorCode err = tex.GetComponentInfo(&numComponents, &componentByteLength);
    if (err != ris_ktx2::KtxErrorCode::Success)
    {
        return emscripten::val::null();
    }
    emscripten::val obj = emscripten::val::object();
    obj.set("numComponents", numComponents);
    obj.set("componentSize", componentByteLength);
    return obj;
}

static ris_ktx2::KtxErrorCode loadTextureImageData(ris_ktx2::Ktx2Texture& tex)
{
    return tex.LoadImageData();
}

static ris_ktx2::KtxErrorCode loadTextureDeflatedImageData(ris_ktx2::Ktx2Texture& tex)
{
    return tex.LoadDeflatedImageData();
}

// ---------------------------------------------------------------------------
// WebGL upload helpers
// ---------------------------------------------------------------------------

// Makes the WebGL context passed as Module.preinitializedWebGLContext current in
// Emscripten's GL layer, registering it on first use. Returns 1 when a context is
// current, 0 when no context is available.
EM_JS(int, EnsureWebGlContextCurrent, (), {
    if (typeof GL === 'undefined') {
        return 0;
    }
    const preinitialized = Module['preinitializedWebGLContext'];
    if (preinitialized) {
        if (GL.currentContext && GL.currentContext.GLctx === preinitialized) {
            return 1;
        }
        for (let handle = 1; handle < GL.contexts.length; ++handle) {
            const registered = GL.contexts[handle];
            if (registered && registered.GLctx === preinitialized) {
                return GL.makeContextCurrent(handle) ? 1 : 0;
            }
        }
        const handle = GL.createContext(preinitialized.canvas, { majorVersion: 2 });
        if (!handle) {
            return 0;
        }
        return GL.makeContextCurrent(handle) ? 1 : 0;
    }
    return GL.currentContext ? 1 : 0;
});

// Returns the WebGLTexture object Emscripten associates with a GL texture name,
// or null when the name is 0 or unknown.
EM_JS(emscripten::EM_VAL, GetWebGlTextureObject, (GLuint texture), {
    if (typeof GL === 'undefined' || texture === 0) {
        return Emval.toHandle(null);
    }
    return Emval.toHandle(GL.textures[texture] || null);
});

// Returns the WebGL context that is current in Emscripten's GL layer, or null.
EM_JS(emscripten::EM_VAL, GetCurrentWebGlContext, (), {
    if (typeof GL === 'undefined' || !GL.currentContext) {
        return Emval.toHandle(null);
    }
    return Emval.toHandle(GL.currentContext.GLctx || null);
});

// Uploads the texture through libktx and returns { error, object, target, ktxError }.
// The shape matches libktx.js and ris-ktx2-ts (KtxWebGLUploadResult): error is the
// WebGL error (0 on success), object is the WebGLTexture (null on failure).
static emscripten::val glUploadTexture(ris_ktx2::Ktx2Texture& tex)
{
    emscripten::val result = emscripten::val::object();
    result.set("object", emscripten::val::null());
    result.set("target", 0);

    if (EnsureWebGlContextCurrent() == 0)
    {
        // Non-zero so callers checking result.error !== 0 see the failure.
        result.set("error", 0x0502); // GL_INVALID_OPERATION
        result.set("ktxError", ris_ktx2::KtxErrorCode::InvalidOperation);
        return result;
    }

    // Drop stale errors so the reported WebGL error belongs to this upload.
    emscripten::val gl = emscripten::val::take_ownership(GetCurrentWebGlContext());
    if (!gl.isNull())
    {
        for (int i = 0; i < 32 && gl.call<int>("getError") != 0; ++i)
        {
        }
    }

    GLuint texture = 0;
    GLenum target = 0;
    GLenum gl_error = 0;
    const ris_ktx2::KtxErrorCode ktx_error = tex.GlUpload(&texture, &target, &gl_error);

    emscripten::val object = emscripten::val::take_ownership(GetWebGlTextureObject(texture));
    uint32_t error = static_cast<uint32_t>(gl_error);
    if (ktx_error != ris_ktx2::KtxErrorCode::Success)
    {
        object = emscripten::val::null();
        if (error == 0 && !gl.isNull())
        {
            error = static_cast<uint32_t>(gl.call<int>("getError"));
        }
        if (error == 0)
        {
            // libktx failed without a WebGL error; report a non-zero error so
            // callers checking result.error !== 0 see the failure.
            error = 0x0502; // GL_INVALID_OPERATION
        }
    }
    else if (object.isNull() && error == 0)
    {
        error = 0x0502;
    }

    result.set("error", error);
    result.set("object", object);
    result.set("target", static_cast<uint32_t>(target));
    result.set("ktxError", ktx_error);
    return result;
}

// ---------------------------------------------------------------------------
// WebGPU upload helpers (emdawnwebgpu)
// ---------------------------------------------------------------------------

// Returns emdawnwebgpu's WebGPU runtime object (exported through EXPORTED_RUNTIME_METHODS).
static emscripten::val webGpuRuntime()
{
    return emscripten::val::module_property("WebGPU");
}

// Uploads the texture to WebGPU and returns { error, object, target, ktxError }, mirroring
// glUpload() and ris-ktx2-ts (KtxWebGPUUploadResult): error is 0 on success, object is the
// created GPUTexture (null on failure), and target is "1d", "2d", "2d-array", "3d", "cube" or "cube-array".
// device is a JS GPUDevice; when it is undefined or null, Module.preinitializedWebGPUDevice is used.
// usage is the WGPUTextureUsage flags of the created texture (0 = TextureBinding | CopyDst).
static emscripten::val wgpuUploadTexture(ris_ktx2::Ktx2Texture& tex, emscripten::val device,
                                        uint64_t usage)
{
    using ris_ktx2::KtxErrorCode;
    emscripten::val result = emscripten::val::object();
    result.set("object", emscripten::val::null());
    // Same target selection as ris-ktx2-ts gpuUpload(): "1d", "2d", "2d-array", "3d", "cube" or "cube-array".
    const char* target = "2d";
    if (tex.IsCubemap())
    {
        target = tex.IsArray() ? "cube-array" : "cube";
    }
    else if (tex.GetNumDimensions() == 3 || tex.GetDepth() > 1)
    {
        target = "3d";
    }
    else if (tex.GetNumDimensions() == 1)
    {
        target = "1d";
    }
    else if (tex.GetNumLayers() > 1)
    {
        target = "2d-array";
    }
    result.set("target", std::string(target));

    if (device.isUndefined() || device.isNull())
    {
        device = emscripten::val::module_property("preinitializedWebGPUDevice");
    }
    emscripten::val webgpu = webGpuRuntime();
    if (device.isUndefined() || device.isNull() || webgpu.isUndefined() ||
        device.typeOf().as<std::string>() != "object" ||
        device["createTexture"].typeOf().as<std::string>() != "function")
    {
        result.set("error", static_cast<uint32_t>(KtxErrorCode::InvalidOperation));
        result.set("ktxError", KtxErrorCode::InvalidOperation);
        return result;
    }

    // Import the JS GPUDevice; the wrapper owns one reference that is released below.
    WGPUDevice wgpu_device =
        reinterpret_cast<WGPUDevice>(static_cast<uintptr_t>(webgpu.call<uintptr_t>("importJsDevice", device)));
    if (wgpu_device == nullptr)
    {
        result.set("error", static_cast<uint32_t>(KtxErrorCode::InvalidOperation));
        result.set("ktxError", KtxErrorCode::InvalidOperation);
        return result;
    }
    // wgpuDeviceGetQueue returns a new reference.
    WGPUQueue queue = wgpuDeviceGetQueue(wgpu_device);

    WGPUTexture texture = nullptr;
    const KtxErrorCode ktx_error = ris_ktx2::WgpuUpload(tex, wgpu_device, queue, usage, &texture);

    if (ktx_error == KtxErrorCode::Success && texture != nullptr)
    {
        emscripten::val object = webgpu.call<emscripten::val>(
            "getJsObject", reinterpret_cast<uintptr_t>(texture));
        // Releasing the emdawnwebgpu wrapper only drops the mapping; the JS GPUTexture stays alive
        // as long as JavaScript holds it.
        wgpuTextureRelease(texture);
        result.set("object", object.isUndefined() ? emscripten::val::null() : object);
    }
    wgpuQueueRelease(queue);
    wgpuDeviceRelease(wgpu_device);

    result.set("error", static_cast<uint32_t>(ktx_error));
    result.set("ktxError", ktx_error);
    return result;
}

static emscripten::val wgpuUploadTextureDefault(ris_ktx2::Ktx2Texture& tex)
{
    return wgpuUploadTexture(tex, emscripten::val::undefined(), 0);
}

static emscripten::val wgpuUploadTextureWithDevice(ris_ktx2::Ktx2Texture& tex, emscripten::val device)
{
    return wgpuUploadTexture(tex, device, 0);
}

static emscripten::val wgpuUploadTextureWithUsage(ris_ktx2::Ktx2Texture& tex, emscripten::val device,
                                                 uint32_t usage)
{
    return wgpuUploadTexture(tex, device, usage);
}

// ---------------------------------------------------------------------------
// Iteration helpers
// ---------------------------------------------------------------------------

static ris_ktx2::KtxErrorCode invokeJsIterateCallback(
    const emscripten::val& callback,
    int mipLevel,
    int face,
    int width,
    int height,
    int depth,
    std::uint64_t faceLodSize,
    void* pixels)
{
    emscripten::val pixelCopy = makeUint8ArrayCopy(
        static_cast<const uint8_t*>(pixels),
        static_cast<size_t>(faceLodSize));
    emscripten::val ret = callback(mipLevel, face, width, height, depth, pixelCopy);
    if (ret.isUndefined() || ret.isNull())
    {
        return ris_ktx2::KtxErrorCode::Success;
    }
    if (ret.isNumber())
    {
        return static_cast<ris_ktx2::KtxErrorCode>(ret.as<uint32_t>());
    }
    return ret.as<ris_ktx2::KtxErrorCode>();
}

static bool isJsFunction(const emscripten::val& callback)
{
    return !callback.isUndefined() && !callback.isNull()
        && callback.typeOf().as<std::string>() == "function";
}

static ris_ktx2::KtxErrorCode iterateTextureLevels(
    ris_ktx2::Ktx2Texture& tex,
    emscripten::val callback)
{
    if (!isJsFunction(callback))
    {
        return ris_ktx2::KtxErrorCode::InvalidValue;
    }
    return tex.IterateLevels(
        [&callback](int mipLevel, int face, int width, int height, int depth,
                    std::uint64_t faceLodSize, void* pixels) {
            return invokeJsIterateCallback(
                callback, mipLevel, face, width, height, depth, faceLodSize, pixels);
        });
}

static ris_ktx2::KtxErrorCode iterateTextureLevelFaces(
    ris_ktx2::Ktx2Texture& tex,
    emscripten::val callback)
{
    if (!isJsFunction(callback))
    {
        return ris_ktx2::KtxErrorCode::InvalidValue;
    }
    return tex.IterateLevelFaces(
        [&callback](int mipLevel, int face, int width, int height, int depth,
                    std::uint64_t faceLodSize, void* pixels) {
            return invokeJsIterateCallback(
                callback, mipLevel, face, width, height, depth, faceLodSize, pixels);
        });
}

static ris_ktx2::KtxErrorCode iterateLoadTextureLevelFaces(
    ris_ktx2::Ktx2Texture& tex,
    emscripten::val callback)
{
    if (!isJsFunction(callback))
    {
        return ris_ktx2::KtxErrorCode::InvalidValue;
    }
    return tex.IterateLoadLevelFaces(
        [&callback](int mipLevel, int face, int width, int height, int depth,
                    std::uint64_t faceLodSize, void* pixels) {
            return invokeJsIterateCallback(
                callback, mipLevel, face, width, height, depth, faceLodSize, pixels);
        });
}

// ---------------------------------------------------------------------------
// Free function helpers
// ---------------------------------------------------------------------------

static std::string getErrorString(ris_ktx2::KtxErrorCode error)
{
    const char* msg = ris_ktx2::ErrorString(error);
    return msg != nullptr ? std::string(msg) : std::string();
}

static std::string getSupercompressionSchemeString(ris_ktx2::SupercompressionScheme scheme)
{
    const char* msg = ris_ktx2::SupercompressionSchemeString(scheme);
    return msg != nullptr ? std::string(msg) : std::string();
}

static std::string getTranscodeFormatString(ris_ktx2::TranscodeFormat format)
{
    const char* msg = ris_ktx2::TranscodeFormatString(format);
    return msg != nullptr ? std::string(msg) : std::string();
}

static void enableConsoleLogging()
{
    ris_ktx2::EnableLogging(nullptr);
}

} // namespace ris_ktx2_wasm

EMSCRIPTEN_BINDINGS(ris_ktx2_module)
{
    // -----------------------------------------------------------------------
    // Enums
    // -----------------------------------------------------------------------
    emscripten::enum_<ris_ktx2::KtxErrorCode>("KtxErrorCode")
        .value("Success", ris_ktx2::KtxErrorCode::Success)
        .value("FileDataError", ris_ktx2::KtxErrorCode::FileDataError)
        .value("FileIsPipe", ris_ktx2::KtxErrorCode::FileIsPipe)
        .value("FileOpenFailed", ris_ktx2::KtxErrorCode::FileOpenFailed)
        .value("FileOverflow", ris_ktx2::KtxErrorCode::FileOverflow)
        .value("FileReadError", ris_ktx2::KtxErrorCode::FileReadError)
        .value("FileSeekError", ris_ktx2::KtxErrorCode::FileSeekError)
        .value("FileUnexpectedEof", ris_ktx2::KtxErrorCode::FileUnexpectedEof)
        .value("FileWriteError", ris_ktx2::KtxErrorCode::FileWriteError)
        .value("GlError", ris_ktx2::KtxErrorCode::GlError)
        .value("InvalidOperation", ris_ktx2::KtxErrorCode::InvalidOperation)
        .value("InvalidValue", ris_ktx2::KtxErrorCode::InvalidValue)
        .value("NotFound", ris_ktx2::KtxErrorCode::NotFound)
        .value("OutOfMemory", ris_ktx2::KtxErrorCode::OutOfMemory)
        .value("TranscodeFailed", ris_ktx2::KtxErrorCode::TranscodeFailed)
        .value("UnknownFileFormat", ris_ktx2::KtxErrorCode::UnknownFileFormat)
        .value("UnsupportedTextureType", ris_ktx2::KtxErrorCode::UnsupportedTextureType)
        .value("UnsupportedFeature", ris_ktx2::KtxErrorCode::UnsupportedFeature)
        .value("LibraryNotLinked", ris_ktx2::KtxErrorCode::LibraryNotLinked)
        .value("DecompressLengthError", ris_ktx2::KtxErrorCode::DecompressLengthError)
        .value("DecompressChecksumError", ris_ktx2::KtxErrorCode::DecompressChecksumError)
        .value("ErrorMaxEnum", ris_ktx2::KtxErrorCode::ErrorMaxEnum);

    emscripten::enum_<ris_ktx2::TextureCreateFlags>("TextureCreateFlags")
        .value("NoFlags", ris_ktx2::TextureCreateFlags::NoFlags)
        .value("LoadImageData", ris_ktx2::TextureCreateFlags::LoadImageData)
        .value("RawKvData", ris_ktx2::TextureCreateFlags::RawKvData)
        .value("SkipKvData", ris_ktx2::TextureCreateFlags::SkipKvData)
        .value("CheckGltfBasisu", ris_ktx2::TextureCreateFlags::CheckGltfBasisu);

    emscripten::enum_<ris_ktx2::TextureCreateStorage>("TextureCreateStorage")
        .value("NoStorage", ris_ktx2::TextureCreateStorage::NoStorage)
        .value("AllocStorage", ris_ktx2::TextureCreateStorage::AllocStorage);

    emscripten::enum_<ris_ktx2::TranscodeFormat>("TranscodeFormat")
        .value("ETC1_RGB", ris_ktx2::TranscodeFormat::ETC1_RGB)
        .value("ETC2_RGBA", ris_ktx2::TranscodeFormat::ETC2_RGBA)
        .value("BC1_RGB", ris_ktx2::TranscodeFormat::BC1_RGB)
        .value("BC3_RGBA", ris_ktx2::TranscodeFormat::BC3_RGBA)
        .value("BC4_R", ris_ktx2::TranscodeFormat::BC4_R)
        .value("BC5_RG", ris_ktx2::TranscodeFormat::BC5_RG)
        .value("BC7_RGBA", ris_ktx2::TranscodeFormat::BC7_RGBA)
        .value("PVRTC1_4_RGB", ris_ktx2::TranscodeFormat::PVRTC1_4_RGB)
        .value("PVRTC1_4_RGBA", ris_ktx2::TranscodeFormat::PVRTC1_4_RGBA)
        .value("ASTC_4x4_RGBA", ris_ktx2::TranscodeFormat::ASTC_4x4_RGBA)
        .value("RGBA32", ris_ktx2::TranscodeFormat::RGBA32)
        .value("RGB565", ris_ktx2::TranscodeFormat::RGB565)
        .value("BGR565", ris_ktx2::TranscodeFormat::BGR565)
        .value("RGBA4444", ris_ktx2::TranscodeFormat::RGBA4444)
        .value("PVRTC2_4_RGB", ris_ktx2::TranscodeFormat::PVRTC2_4_RGB)
        .value("PVRTC2_4_RGBA", ris_ktx2::TranscodeFormat::PVRTC2_4_RGBA)
        .value("ETC2_EAC_R11", ris_ktx2::TranscodeFormat::ETC2_EAC_R11)
        .value("ETC2_EAC_RG11", ris_ktx2::TranscodeFormat::ETC2_EAC_RG11)
        .value("ETC", ris_ktx2::TranscodeFormat::ETC)
        .value("BC1_OR_3", ris_ktx2::TranscodeFormat::BC1_OR_3)
        .value("NOSELECTION", ris_ktx2::TranscodeFormat::NOSELECTION)
        .value("BC7_M6_RGB", ris_ktx2::TranscodeFormat::BC7_M6_RGB)
        .value("BC7_M5_RGBA", ris_ktx2::TranscodeFormat::BC7_M5_RGBA);

    emscripten::enum_<ris_ktx2::TranscodeFlags>("TranscodeFlags")
        .value("None", ris_ktx2::TranscodeFlags::None)
        .value("PvrtcDecodeToNextPow2", ris_ktx2::TranscodeFlags::PvrtcDecodeToNextPow2)
        .value("TranscodeAlphaDataToOpaqueFormats", ris_ktx2::TranscodeFlags::TranscodeAlphaDataToOpaqueFormats)
        .value("HighQuality", ris_ktx2::TranscodeFlags::HighQuality);

    emscripten::enum_<ris_ktx2::UastcFlags>("UastcFlags")
        .value("LevelFastest", ris_ktx2::UastcFlags::LevelFastest)
        .value("LevelFaster", ris_ktx2::UastcFlags::LevelFaster)
        .value("LevelDefault", ris_ktx2::UastcFlags::LevelDefault)
        .value("LevelSlower", ris_ktx2::UastcFlags::LevelSlower)
        .value("LevelVerySlow", ris_ktx2::UastcFlags::LevelVerySlow)
        .value("MaxLevel", ris_ktx2::UastcFlags::MaxLevel)
        .value("LevelMask", ris_ktx2::UastcFlags::LevelMask)
        .value("FavorUastcError", ris_ktx2::UastcFlags::FavorUastcError)
        .value("FavorBc7Error", ris_ktx2::UastcFlags::FavorBc7Error)
        .value("Etc1FasterHints", ris_ktx2::UastcFlags::Etc1FasterHints)
        .value("Etc1FastestHints", ris_ktx2::UastcFlags::Etc1FastestHints)
        .value("Etc1DisableFlipAndIndividual", ris_ktx2::UastcFlags::Etc1DisableFlipAndIndividual);

    emscripten::enum_<ris_ktx2::SupercompressionScheme>("SupercompressionScheme")
        .value("None", ris_ktx2::SupercompressionScheme::None)
        .value("BasisLz", ris_ktx2::SupercompressionScheme::BasisLz)
        .value("Zstd", ris_ktx2::SupercompressionScheme::Zstd)
        .value("Zlib", ris_ktx2::SupercompressionScheme::Zlib)
        .value("BeginRange", ris_ktx2::SupercompressionScheme::BeginRange)
        .value("EndRange", ris_ktx2::SupercompressionScheme::EndRange)
        .value("BeginVendorRange", ris_ktx2::SupercompressionScheme::BeginVendorRange)
        .value("EndVendorRange", ris_ktx2::SupercompressionScheme::EndVendorRange)
        .value("BeginReserved", ris_ktx2::SupercompressionScheme::BeginReserved);

    emscripten::enum_<ris_ktx2::ColorModel>("ColorModel")
        .value("Unspecified", ris_ktx2::ColorModel::Unspecified)
        .value("RgbSda", ris_ktx2::ColorModel::RgbSda)
        .value("YuvSda", ris_ktx2::ColorModel::YuvSda)
        .value("YiqSda", ris_ktx2::ColorModel::YiqSda)
        .value("LabSda", ris_ktx2::ColorModel::LabSda)
        .value("Cmyka", ris_ktx2::ColorModel::Cmyka)
        .value("Xyzw", ris_ktx2::ColorModel::Xyzw)
        .value("HsvaAng", ris_ktx2::ColorModel::HsvaAng)
        .value("HslaAng", ris_ktx2::ColorModel::HslaAng)
        .value("HsvaHex", ris_ktx2::ColorModel::HsvaHex)
        .value("HslaHex", ris_ktx2::ColorModel::HslaHex)
        .value("Ycgcoa", ris_ktx2::ColorModel::Ycgcoa)
        .value("Yccbccrc", ris_ktx2::ColorModel::Yccbccrc)
        .value("Ictcp", ris_ktx2::ColorModel::Ictcp)
        .value("CieXyz", ris_ktx2::ColorModel::CieXyz)
        .value("CieXyy", ris_ktx2::ColorModel::CieXyy)
        .value("Dxt1a", ris_ktx2::ColorModel::Dxt1a)
        .value("Bc1a", ris_ktx2::ColorModel::Bc1a)
        .value("Dxt2", ris_ktx2::ColorModel::Dxt2)
        .value("Dxt3", ris_ktx2::ColorModel::Dxt3)
        .value("Bc2", ris_ktx2::ColorModel::Bc2)
        .value("Dxt4", ris_ktx2::ColorModel::Dxt4)
        .value("Dxt5", ris_ktx2::ColorModel::Dxt5)
        .value("Bc3", ris_ktx2::ColorModel::Bc3)
        .value("Ati1n", ris_ktx2::ColorModel::Ati1n)
        .value("Dxt5a", ris_ktx2::ColorModel::Dxt5a)
        .value("Bc4", ris_ktx2::ColorModel::Bc4)
        .value("Ati2nXy", ris_ktx2::ColorModel::Ati2nXy)
        .value("Dxn", ris_ktx2::ColorModel::Dxn)
        .value("Bc5", ris_ktx2::ColorModel::Bc5)
        .value("Bc6h", ris_ktx2::ColorModel::Bc6h)
        .value("Bc7", ris_ktx2::ColorModel::Bc7)
        .value("Etc1", ris_ktx2::ColorModel::Etc1)
        .value("Etc2", ris_ktx2::ColorModel::Etc2)
        .value("Astc", ris_ktx2::ColorModel::Astc)
        .value("Etc1s", ris_ktx2::ColorModel::Etc1s)
        .value("Pvrtc", ris_ktx2::ColorModel::Pvrtc)
        .value("Pvrtc2", ris_ktx2::ColorModel::Pvrtc2)
        .value("Uastc", ris_ktx2::ColorModel::Uastc)
        .value("Max", ris_ktx2::ColorModel::Max);

    emscripten::enum_<ris_ktx2::TransferFunction>("TransferFunction")
        .value("Unspecified", ris_ktx2::TransferFunction::Unspecified)
        .value("Linear", ris_ktx2::TransferFunction::Linear)
        .value("Srgb", ris_ktx2::TransferFunction::Srgb)
        .value("SrgbEotf", ris_ktx2::TransferFunction::SrgbEotf)
        .value("Scrgb", ris_ktx2::TransferFunction::Scrgb)
        .value("ScrgbEotf", ris_ktx2::TransferFunction::ScrgbEotf)
        .value("Itu", ris_ktx2::TransferFunction::Itu)
        .value("ItuOetf", ris_ktx2::TransferFunction::ItuOetf)
        .value("Bt601", ris_ktx2::TransferFunction::Bt601)
        .value("Bt601Oetf", ris_ktx2::TransferFunction::Bt601Oetf)
        .value("Bt709", ris_ktx2::TransferFunction::Bt709)
        .value("Bt709Oetf", ris_ktx2::TransferFunction::Bt709Oetf)
        .value("Bt2020", ris_ktx2::TransferFunction::Bt2020)
        .value("Bt2020Oetf", ris_ktx2::TransferFunction::Bt2020Oetf)
        .value("Smtpe170m", ris_ktx2::TransferFunction::Smtpe170m)
        .value("Smtpe170mOetf", ris_ktx2::TransferFunction::Smtpe170mOetf)
        .value("Smtpe170mEotf", ris_ktx2::TransferFunction::Smtpe170mEotf)
        .value("Ntsc", ris_ktx2::TransferFunction::Ntsc)
        .value("NtscEotf", ris_ktx2::TransferFunction::NtscEotf)
        .value("Slog", ris_ktx2::TransferFunction::Slog)
        .value("SlogOetf", ris_ktx2::TransferFunction::SlogOetf)
        .value("Slog2", ris_ktx2::TransferFunction::Slog2)
        .value("Slog2Oetf", ris_ktx2::TransferFunction::Slog2Oetf)
        .value("Bt1886", ris_ktx2::TransferFunction::Bt1886)
        .value("Bt1886Eotf", ris_ktx2::TransferFunction::Bt1886Eotf)
        .value("HlgOetf", ris_ktx2::TransferFunction::HlgOetf)
        .value("HlgEotf", ris_ktx2::TransferFunction::HlgEotf)
        .value("PqEotf", ris_ktx2::TransferFunction::PqEotf)
        .value("PqOetf", ris_ktx2::TransferFunction::PqOetf)
        .value("DciP3", ris_ktx2::TransferFunction::DciP3)
        .value("DciP3Eotf", ris_ktx2::TransferFunction::DciP3Eotf)
        .value("PalOetf", ris_ktx2::TransferFunction::PalOetf)
        .value("Pal625Eotf", ris_ktx2::TransferFunction::Pal625Eotf)
        .value("St240", ris_ktx2::TransferFunction::St240)
        .value("St240Oetf", ris_ktx2::TransferFunction::St240Oetf)
        .value("St240Eotf", ris_ktx2::TransferFunction::St240Eotf)
        .value("Acescc", ris_ktx2::TransferFunction::Acescc)
        .value("AcesccOetf", ris_ktx2::TransferFunction::AcesccOetf)
        .value("Acescct", ris_ktx2::TransferFunction::Acescct)
        .value("AcescctOetf", ris_ktx2::TransferFunction::AcescctOetf)
        .value("AdobeRgb", ris_ktx2::TransferFunction::AdobeRgb)
        .value("AdobeRgbEotf", ris_ktx2::TransferFunction::AdobeRgbEotf)
        .value("HlgUnnormalizedOetf", ris_ktx2::TransferFunction::HlgUnnormalizedOetf)
        .value("Max", ris_ktx2::TransferFunction::Max);

    emscripten::enum_<ris_ktx2::AstcBlockDimension>("AstcBlockDimension")
        .value("D4x4", ris_ktx2::AstcBlockDimension::D4x4)
        .value("D5x4", ris_ktx2::AstcBlockDimension::D5x4)
        .value("D5x5", ris_ktx2::AstcBlockDimension::D5x5)
        .value("D6x5", ris_ktx2::AstcBlockDimension::D6x5)
        .value("D6x6", ris_ktx2::AstcBlockDimension::D6x6)
        .value("D8x5", ris_ktx2::AstcBlockDimension::D8x5)
        .value("D8x6", ris_ktx2::AstcBlockDimension::D8x6)
        .value("D10x5", ris_ktx2::AstcBlockDimension::D10x5)
        .value("D10x6", ris_ktx2::AstcBlockDimension::D10x6)
        .value("D8x8", ris_ktx2::AstcBlockDimension::D8x8)
        .value("D10x8", ris_ktx2::AstcBlockDimension::D10x8)
        .value("D10x10", ris_ktx2::AstcBlockDimension::D10x10)
        .value("D12x10", ris_ktx2::AstcBlockDimension::D12x10)
        .value("D12x12", ris_ktx2::AstcBlockDimension::D12x12)
        .value("D3x3x3", ris_ktx2::AstcBlockDimension::D3x3x3)
        .value("D4x3x3", ris_ktx2::AstcBlockDimension::D4x3x3)
        .value("D4x4x3", ris_ktx2::AstcBlockDimension::D4x4x3)
        .value("D4x4x4", ris_ktx2::AstcBlockDimension::D4x4x4)
        .value("D5x4x4", ris_ktx2::AstcBlockDimension::D5x4x4)
        .value("D5x5x4", ris_ktx2::AstcBlockDimension::D5x5x4)
        .value("D5x5x5", ris_ktx2::AstcBlockDimension::D5x5x5)
        .value("D6x5x5", ris_ktx2::AstcBlockDimension::D6x5x5)
        .value("D6x6x5", ris_ktx2::AstcBlockDimension::D6x6x5)
        .value("D6x6x6", ris_ktx2::AstcBlockDimension::D6x6x6)
        .value("Max", ris_ktx2::AstcBlockDimension::Max);

    emscripten::enum_<ris_ktx2::AstcQualityLevel>("AstcQualityLevel")
        .value("Fastest", ris_ktx2::AstcQualityLevel::Fastest)
        .value("Fast", ris_ktx2::AstcQualityLevel::Fast)
        .value("Medium", ris_ktx2::AstcQualityLevel::Medium)
        .value("Thorough", ris_ktx2::AstcQualityLevel::Thorough)
        .value("Exhaustive", ris_ktx2::AstcQualityLevel::Exhaustive)
        .value("Max", ris_ktx2::AstcQualityLevel::Max);

    emscripten::enum_<ris_ktx2::AstcEncoderMode>("AstcEncoderMode")
        .value("Default", ris_ktx2::AstcEncoderMode::Default)
        .value("Ldr", ris_ktx2::AstcEncoderMode::Ldr)
        .value("Hdr", ris_ktx2::AstcEncoderMode::Hdr)
        .value("Max", ris_ktx2::AstcEncoderMode::Max);

    emscripten::enum_<ris_ktx2::Primaries>("Primaries")
        .value("Unspecified", ris_ktx2::Primaries::Unspecified)
        .value("Bt709", ris_ktx2::Primaries::Bt709)
        .value("Srgb", ris_ktx2::Primaries::Srgb)
        .value("Bt601Ebu", ris_ktx2::Primaries::Bt601Ebu)
        .value("Bt601Smpte", ris_ktx2::Primaries::Bt601Smpte)
        .value("Bt2020", ris_ktx2::Primaries::Bt2020)
        .value("Bt2100", ris_ktx2::Primaries::Bt2100)
        .value("CieXyz", ris_ktx2::Primaries::CieXyz)
        .value("Aces", ris_ktx2::Primaries::Aces)
        .value("Acescc", ris_ktx2::Primaries::Acescc)
        .value("Ntsc1953", ris_ktx2::Primaries::Ntsc1953)
        .value("Pal525", ris_ktx2::Primaries::Pal525)
        .value("DisplayP3", ris_ktx2::Primaries::DisplayP3)
        .value("AdobeRgb", ris_ktx2::Primaries::AdobeRgb)
        .value("Max", ris_ktx2::Primaries::Max);

    // -----------------------------------------------------------------------
    // Structs
    // -----------------------------------------------------------------------
    emscripten::value_object<ris_ktx2_wasm::ImageOffsetResult>("ImageOffsetResult")
        .field("error", &ris_ktx2_wasm::ImageOffsetResult::error)
        .field("offset", &ris_ktx2_wasm::ImageOffsetResult::offset);

    emscripten::class_<ris_ktx2::TextureCreateInfo>("TextureCreateInfo")
        .constructor<>()
        .property("vkFormat", &ris_ktx2_wasm::getCreateInfoVkFormat, &ris_ktx2_wasm::setCreateInfoVkFormat)
        .property("baseWidth", &ris_ktx2::TextureCreateInfo::base_width)
        .property("baseHeight", &ris_ktx2::TextureCreateInfo::base_height)
        .property("baseDepth", &ris_ktx2::TextureCreateInfo::base_depth)
        .property("numDimensions", &ris_ktx2::TextureCreateInfo::num_dimensions)
        .property("numLevels", &ris_ktx2::TextureCreateInfo::num_levels)
        .property("numLayers", &ris_ktx2::TextureCreateInfo::num_layers)
        .property("numFaces", &ris_ktx2::TextureCreateInfo::num_faces)
        .property("isArray", &ris_ktx2::TextureCreateInfo::is_array)
        .property("isCubemap", &ris_ktx2_wasm::getCreateInfoIsCubemap, &ris_ktx2_wasm::setCreateInfoIsCubemap)
        .property("generateMipmaps", &ris_ktx2::TextureCreateInfo::generate_mipmaps);

    emscripten::class_<ris_ktx2::AstcParams>("AstcParams")
        .constructor<>()
        .property("qualityLevel", &ris_ktx2::AstcParams::quality_level)
        .property("verbose", &ris_ktx2::AstcParams::verbose)
        .property("blockDimension", &ris_ktx2::AstcParams::block_dimension)
        .property("inputSwizzle", &ris_ktx2_wasm::getAstcInputSwizzle, &ris_ktx2_wasm::setAstcInputSwizzle)
        .property("mode", &ris_ktx2::AstcParams::mode)
        .property("normalMap", &ris_ktx2::AstcParams::normal_map)
        .property("threadCount", &ris_ktx2::AstcParams::thread_count)
        .property("perceptual", &ris_ktx2::AstcParams::perceptual);

    emscripten::class_<ris_ktx2::BasisParams>("BasisParams")
        .constructor<>()
        .property("compressionLevel", &ris_ktx2::BasisParams::compression_level)
        .property("qualityLevel", &ris_ktx2::BasisParams::quality_level)
        .property("normalMap", &ris_ktx2::BasisParams::normal_map)
        .property("threadCount", &ris_ktx2::BasisParams::thread_count)
        .property("uastc", &ris_ktx2::BasisParams::uastc)
        .property("uastcFlags", &ris_ktx2_wasm::getBasisUastcFlags, &ris_ktx2_wasm::setBasisUastcFlags)
        .property("uastcRDO", &ris_ktx2::BasisParams::uastc_rdo)
        .property("uastcRDOQualityScalar", &ris_ktx2::BasisParams::uastc_rdo_quality_scalar)
        .property("verbose", &ris_ktx2::BasisParams::verbose)
        .property("inputSwizzle", &ris_ktx2_wasm::getBasisInputSwizzle, &ris_ktx2_wasm::setBasisInputSwizzle)
        .property("maxEndpoints", &ris_ktx2::BasisParams::max_endpoints)
        .property("endpointRDOThreshold", &ris_ktx2::BasisParams::endpoint_rdo_threshold)
        .property("maxSelectors", &ris_ktx2::BasisParams::max_selectors)
        .property("selectorRDOThreshold", &ris_ktx2::BasisParams::selector_rdo_threshold)
        .property("noEndpointRDO", &ris_ktx2::BasisParams::no_endpoint_rdo)
        .property("noSelectorRDO", &ris_ktx2::BasisParams::no_selector_rdo)
        .property("separateRGToRGB_A", &ris_ktx2::BasisParams::separate_rg_to_rgb_a)
        .property("preSwizzle", &ris_ktx2::BasisParams::pre_swizzle)
        .property("uastcRDODictSize", &ris_ktx2::BasisParams::uastc_rdo_dict_size)
        .property("uastcRDOMaxSmoothBlockErrorScale", &ris_ktx2::BasisParams::uastc_rdo_max_smooth_block_error_scale)
        .property("uastcRDOMaxSmoothBlockStdDev", &ris_ktx2::BasisParams::uastc_rdo_max_smooth_block_std_dev)
        .property("uastcRDODontFavorSimplerModes", &ris_ktx2::BasisParams::uastc_rdo_dont_favor_simpler_modes)
        .property("uastcRDONoMultithreading", &ris_ktx2::BasisParams::uastc_rdo_no_multithreading)
        .property("noSSE", &ris_ktx2::BasisParams::no_sse);

    // -----------------------------------------------------------------------
    // Ktx2Texture
    // -----------------------------------------------------------------------
    emscripten::class_<ris_ktx2::Ktx2Texture>("Ktx2Texture")
        .smart_ptr<std::shared_ptr<ris_ktx2::Ktx2Texture>>("Ktx2Texture")
        .constructor<>()
        .class_function("create", &ris_ktx2_wasm::createTextureDefault)
        .class_function("create", &ris_ktx2_wasm::createTextureWithStorage)
        .class_function("createFromMemory", &ris_ktx2_wasm::createFromMemoryDefault)
        .class_function("createFromMemory", &ris_ktx2_wasm::createFromMemoryWithFlags)
        .function("isValid", &ris_ktx2::Ktx2Texture::IsValid)
        .function("getLastError", &ris_ktx2::Ktx2Texture::GetLastError)
        .function("getWidth", &ris_ktx2::Ktx2Texture::GetWidth)
        .function("getHeight", &ris_ktx2::Ktx2Texture::GetHeight)
        .function("getDepth", &ris_ktx2::Ktx2Texture::GetDepth)
        .function("getNumDimensions", &ris_ktx2::Ktx2Texture::GetNumDimensions)
        .function("getNumLevels", &ris_ktx2::Ktx2Texture::GetNumLevels)
        .function("getNumLayers", &ris_ktx2::Ktx2Texture::GetNumLayers)
        .function("getNumFaces", &ris_ktx2::Ktx2Texture::GetNumFaces)
        .function("getVkFormat", &ris_ktx2_wasm::getTextureVkFormat)
        .function("getSupercompressionScheme", &ris_ktx2::Ktx2Texture::GetSupercompressionScheme)
        .function("getColorModel", &ris_ktx2::Ktx2Texture::GetColorModel)
        .function("getTransferFunction", &ris_ktx2::Ktx2Texture::GetTransferFunction)
        .function("getPrimaries", &ris_ktx2::Ktx2Texture::GetPrimaries)
        .function("setTransferFunction", &ris_ktx2::Ktx2Texture::SetTransferFunction)
        .function("setPrimaries", &ris_ktx2::Ktx2Texture::SetPrimaries)
        .function("isArray", &ris_ktx2::Ktx2Texture::IsArray)
        .function("isCubemap", &ris_ktx2::Ktx2Texture::IsCubemap)
        .function("isCompressed", &ris_ktx2::Ktx2Texture::IsCompressed)
        .function("getGenerateMipmaps", &ris_ktx2::Ktx2Texture::GetGenerateMipmaps)
        .function("needsTranscoding", &ris_ktx2::Ktx2Texture::NeedsTranscoding)
        .function("getDataSize", &ris_ktx2::Ktx2Texture::GetDataSize)
        .function("getDataSizeUncompressed", &ris_ktx2::Ktx2Texture::GetDataSizeUncompressed)
        .function("loadImageData", &ris_ktx2_wasm::loadTextureImageData)
        .function("loadDeflatedImageData", &ris_ktx2_wasm::loadTextureDeflatedImageData)
        .function("getData", &ris_ktx2_wasm::getTextureData)
        .function("getImage", &ris_ktx2_wasm::getTextureImage)
        .function("getImageOffset", &ris_ktx2_wasm::getTextureImageOffset)
        .function("getImageSize", &ris_ktx2::Ktx2Texture::GetImageSize)
        .function("getLevelSize", &ris_ktx2::Ktx2Texture::GetLevelSize)
        .function("getRowPitch", &ris_ktx2::Ktx2Texture::GetRowPitch)
        .function("getElementSize", &ris_ktx2::Ktx2Texture::GetElementSize)
        .function("getPremultipliedAlpha", &ris_ktx2::Ktx2Texture::GetPremultipliedAlpha)
        .function("getNumComponents", &ris_ktx2::Ktx2Texture::GetNumComponents)
        .function("getComponentInfo", &ris_ktx2_wasm::getTextureComponentInfo)
        .function("getDfd", &ris_ktx2_wasm::getTextureDfd)
        .function("getDfdSize", &ris_ktx2::Ktx2Texture::GetDfdSize)
        .function("getOrientation", &ris_ktx2_wasm::getTextureOrientation)
        .function("isVideo", &ris_ktx2::Ktx2Texture::IsVideo)
        .function("getDuration", &ris_ktx2::Ktx2Texture::GetDuration)
        .function("getTimescale", &ris_ktx2::Ktx2Texture::GetTimescale)
        .function("getLoopcount", &ris_ktx2::Ktx2Texture::GetLoopcount)
        .function("iterateLevels", &ris_ktx2_wasm::iterateTextureLevels)
        .function("iterateLevelFaces", &ris_ktx2_wasm::iterateTextureLevelFaces)
        .function("iterateLoadLevelFaces", &ris_ktx2_wasm::iterateLoadTextureLevelFaces)
        .function("setImageFromMemory", &ris_ktx2_wasm::setTextureImageFromMemory)
        .function("writeToMemory", &ris_ktx2_wasm::writeTextureToMemory)
        .function("transcodeBasis", &ris_ktx2_wasm::transcodeBasisDefault)
        .function("transcodeBasis", &ris_ktx2_wasm::transcodeBasisWithFlags)
        .function("compressBasis", &ris_ktx2::Ktx2Texture::CompressBasis)
        .function("compressBasisEx", &ris_ktx2::Ktx2Texture::CompressBasisEx)
        .function("compressAstc", &ris_ktx2::Ktx2Texture::CompressAstc)
        .function("compressAstcEx", &ris_ktx2::Ktx2Texture::CompressAstcEx)
        .function("decodeAstc", &ris_ktx2::Ktx2Texture::DecodeAstc)
        .function("deflateZstd", &ris_ktx2::Ktx2Texture::DeflateZstd)
        .function("deflateZlib", &ris_ktx2::Ktx2Texture::DeflateZlib)
        .function("convertCompact", &ris_ktx2_wasm::convertTextureCompact)
        .function("createCopy", &ris_ktx2_wasm::createTextureCopy)
        .function("addKVPairString", &ris_ktx2_wasm::addTextureKVPairString)
        .function("addKVPair", &ris_ktx2_wasm::addTextureKVPair)
        .function("deleteKVPair", &ris_ktx2_wasm::deleteTextureKVPair)
        .function("findValue", &ris_ktx2_wasm::findTextureValue)
        .function("getKVPairCount", &ris_ktx2::Ktx2Texture::GetKVPairCount)
        .function("getKVPair", &ris_ktx2_wasm::getTextureKVPair)
        .function("getKVData", &ris_ktx2_wasm::getTextureKVData)
        .function("getKVDataLen", &ris_ktx2::Ktx2Texture::GetKVDataLen)
        .function("glUpload", &ris_ktx2_wasm::glUploadTexture)
        .function("wgpuUpload", &ris_ktx2_wasm::wgpuUploadTextureDefault)
        .function("wgpuUpload", &ris_ktx2_wasm::wgpuUploadTextureWithDevice)
        .function("wgpuUpload", &ris_ktx2_wasm::wgpuUploadTextureWithUsage)
        .function("reset", static_cast<void (ris_ktx2::Ktx2Texture::*)() noexcept>(&ris_ktx2::Ktx2Texture::Reset));

    // -----------------------------------------------------------------------
    // Free functions
    // -----------------------------------------------------------------------
    emscripten::function("errorString", &ris_ktx2_wasm::getErrorString);
    emscripten::function("supercompressionSchemeString", &ris_ktx2_wasm::getSupercompressionSchemeString);
    emscripten::function("transcodeFormatString", &ris_ktx2_wasm::getTranscodeFormatString);
    emscripten::function("enableLogging", &ris_ktx2_wasm::enableConsoleLogging);
    emscripten::function("isLoggingEnabled", &ris_ktx2::IsLoggingEnabled);
}

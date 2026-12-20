/**
 * @file embind.cpp
 * @brief Emscripten Embind bindings exposing the ris_ktx2 C++ API to JavaScript and TypeScript.
 *
 * Vulkan is omitted on WebAssembly; WebGPU and WebGL texture uploads are handled in JavaScript.
 *
 * @note AI-generated documentation.
 */

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <ris-ktx2/ris_ktx2.hpp>

namespace ris_ktx2_wasm
{

/**
 * @brief Result returned by Ktx2Texture::getImageOffset() in JavaScript/TypeScript.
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
    return static_cast<uint32_t>(info.vkFormat);
}

static void setCreateInfoVkFormat(ris_ktx2::TextureCreateInfo& info, uint32_t vkFormat)
{
    info.vkFormat = static_cast<VkFormat>(vkFormat);
}

static bool getCreateInfoIsCubemap(const ris_ktx2::TextureCreateInfo& info)
{
    return info.numFaces == 6;
}

static void setCreateInfoIsCubemap(ris_ktx2::TextureCreateInfo& info, bool value)
{
    info.numFaces = value ? 6 : (info.numFaces == 6 ? 1 : info.numFaces);
}

// ---------------------------------------------------------------------------
// AstcParams property helpers
// ---------------------------------------------------------------------------

static uint32_t getAstcQualityLevel(const ris_ktx2::AstcParams& params)
{
    return static_cast<uint32_t>(params.qualityLevel);
}

static void setAstcQualityLevel(ris_ktx2::AstcParams& params, uint32_t value)
{
    params.qualityLevel = static_cast<ktx_pack_astc_quality_levels_e>(value);
}

static uint32_t getAstcBlockDimension(const ris_ktx2::AstcParams& params)
{
    return static_cast<uint32_t>(params.blockDimension);
}

static void setAstcBlockDimension(ris_ktx2::AstcParams& params, uint32_t value)
{
    params.blockDimension = static_cast<ktx_pack_astc_block_dimension_e>(value);
}

static std::string getAstcInputSwizzle(const ris_ktx2::AstcParams& params)
{
    return std::string(params.inputSwizzle, 4);
}

static void setAstcInputSwizzle(ris_ktx2::AstcParams& params, const std::string& swizzle)
{
    std::memset(params.inputSwizzle, 0, sizeof(params.inputSwizzle));
    const size_t len = swizzle.size() < 4 ? swizzle.size() : 4;
    if (len > 0)
    {
        std::memcpy(params.inputSwizzle, swizzle.data(), len);
    }
}

// ---------------------------------------------------------------------------
// BasisParams property helpers
// ---------------------------------------------------------------------------

static uint32_t getBasisUastcFlags(const ris_ktx2::BasisParams& params)
{
    return static_cast<uint32_t>(params.uastcFlags);
}

static void setBasisUastcFlags(ris_ktx2::BasisParams& params, uint32_t flags)
{
    params.uastcFlags = static_cast<ris_ktx2::UastcFlags>(flags);
}

static std::string getBasisInputSwizzle(const ris_ktx2::BasisParams& params)
{
    size_t len = 0;
    while (len < 4 && params.inputSwizzle[len] != '\0')
    {
        ++len;
    }
    return std::string(params.inputSwizzle, len);
}

static void setBasisInputSwizzle(ris_ktx2::BasisParams& params, const std::string& swizzle)
{
    std::memset(params.inputSwizzle, 0, sizeof(params.inputSwizzle));
    const size_t len = swizzle.size() < 4 ? swizzle.size() : 4;
    if (len > 0)
    {
        std::memcpy(params.inputSwizzle, swizzle.data(), len);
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
        ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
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
        (createFlags & static_cast<uint32_t>(ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA)) != 0;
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
        static_cast<uint32_t>(ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA));
}

static uint32_t getTextureVkFormat(const ris_ktx2::Ktx2Texture& tex)
{
    return static_cast<uint32_t>(tex.getVkFormat());
}

static emscripten::val getTextureData(const ris_ktx2::Ktx2Texture& tex)
{
    return makeUint8ArrayCopy(tex.getData(), tex.getDataSize());
}

static emscripten::val getTextureImage(
    const ris_ktx2::Ktx2Texture& tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice)
{
    size_t offset = 0;
    const ris_ktx2::KtxErrorCode err = tex.getImageOffset(level, layer, faceSlice, &offset);
    if (err != ris_ktx2::KtxErrorCode::SUCCESS)
    {
        return emscripten::val::null();
    }
    const size_t imageSize = tex.getImageSize(level);
    const uint8_t* data = tex.getData();
    const size_t dataSize = tex.getDataSize();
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
    ImageOffsetResult result{ris_ktx2::KtxErrorCode::SUCCESS, 0};
    result.error = tex.getImageOffset(level, layer, faceSlice, &result.offset);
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
    return tex.setImageFromMemory(level, layer, faceSlice, buffer.data(), buffer.size());
}

static emscripten::val writeTextureToMemory(const ris_ktx2::Ktx2Texture& tex)
{
    uint8_t* rawBytes = nullptr;
    size_t rawSize = 0;
    const ris_ktx2::KtxErrorCode err = tex.writeToMemory(&rawBytes, &rawSize);
    if (err != ris_ktx2::KtxErrorCode::SUCCESS || rawBytes == nullptr)
    {
        if (rawBytes != nullptr)
        {
            ris_ktx2::Ktx2Texture::freeMemory(rawBytes);
        }
        return emscripten::val::null();
    }
    emscripten::val out = makeUint8ArrayCopy(rawBytes, rawSize);
    ris_ktx2::Ktx2Texture::freeMemory(rawBytes);
    return out;
}

static ris_ktx2::KtxErrorCode transcodeBasisDefault(
    ris_ktx2::Ktx2Texture& tex,
    ris_ktx2::TranscodeFormat fmt)
{
    return tex.transcodeBasis(fmt, ris_ktx2::TranscodeFlags::NONE);
}

static ris_ktx2::KtxErrorCode transcodeBasisWithFlags(
    ris_ktx2::Ktx2Texture& tex,
    ris_ktx2::TranscodeFormat fmt,
    uint32_t transcodeFlags)
{
    return tex.transcodeBasis(fmt, static_cast<ris_ktx2::TranscodeFlags>(transcodeFlags));
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> createTextureCopy(const ris_ktx2::Ktx2Texture& tex)
{
    std::shared_ptr<ris_ktx2::Ktx2Texture> out = std::make_shared<ris_ktx2::Ktx2Texture>();
    tex.createCopy(*out);
    return out;
}

static std::shared_ptr<ris_ktx2::Ktx2Texture> convertTextureCompact(
    const ris_ktx2::Ktx2Texture& tex,
    uint32_t vkFormat)
{
    std::shared_ptr<ris_ktx2::Ktx2Texture> out = std::make_shared<ris_ktx2::Ktx2Texture>();
    tex.convertCompact(static_cast<VkFormat>(vkFormat), *out);
    return out;
}

static ris_ktx2::KtxErrorCode addTextureKVPairString(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key,
    const std::string& value)
{
    return tex.addKVPairString(key.c_str(), value.c_str());
}

static ris_ktx2::KtxErrorCode addTextureKVPair(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key,
    emscripten::val bytes)
{
    std::vector<uint8_t> buffer = emscripten::vecFromJSArray<uint8_t>(bytes);
    return tex.addKVPair(key.c_str(), static_cast<uint32_t>(buffer.size()), buffer.data());
}

static ris_ktx2::KtxErrorCode deleteTextureKVPair(
    ris_ktx2::Ktx2Texture& tex,
    const std::string& key)
{
    return tex.deleteKVPair(key.c_str());
}

static emscripten::val findTextureValue(
    const ris_ktx2::Ktx2Texture& tex,
    const std::string& key)
{
    uint32_t valueLen = 0;
    void* valuePtr = nullptr;
    const ris_ktx2::KtxErrorCode err = tex.findValue(key.c_str(), &valueLen, &valuePtr);
    if (err != ris_ktx2::KtxErrorCode::SUCCESS)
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
    const ris_ktx2::KtxErrorCode err = tex.getKVPair(index, &key, &keyLen, &value, &valueLen);
    if (err != ris_ktx2::KtxErrorCode::SUCCESS || key == nullptr)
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
    return makeUint8ArrayCopy(tex.getKVData(), static_cast<size_t>(tex.getKVDataLen()));
}

static emscripten::val getTextureDfd(const ris_ktx2::Ktx2Texture& tex)
{
    const uint32_t* dfd = tex.getDfd();
    const uint32_t dfdSize = tex.getDfdSize();
    return makeUint8ArrayCopy(reinterpret_cast<const uint8_t*>(dfd), static_cast<size_t>(dfdSize));
}

static std::string getTextureOrientation(const ris_ktx2::Ktx2Texture& tex)
{
    ktxOrientationX x = static_cast<ktxOrientationX>(0);
    ktxOrientationY y = static_cast<ktxOrientationY>(0);
    ktxOrientationZ z = static_cast<ktxOrientationZ>(0);
    if (tex.getOrientation(&x, &y, &z) != ris_ktx2::KtxErrorCode::SUCCESS)
    {
        return std::string();
    }
    const uint32_t dims = tex.getNumDimensions();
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
    const ris_ktx2::KtxErrorCode err = tex.getComponentInfo(&numComponents, &componentByteLength);
    if (err != ris_ktx2::KtxErrorCode::SUCCESS)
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
    return tex.loadImageData();
}

static ris_ktx2::KtxErrorCode loadTextureDeflatedImageData(ris_ktx2::Ktx2Texture& tex)
{
    return tex.loadDeflatedImageData();
}

// ---------------------------------------------------------------------------
// Free function helpers
// ---------------------------------------------------------------------------

static std::string getErrorString(ris_ktx2::KtxErrorCode error)
{
    const char* msg = ris_ktx2::errorString(error);
    return msg != nullptr ? std::string(msg) : std::string();
}

static void enableConsoleLogging()
{
    ris_ktx2::enableLogging(nullptr);
}

} // namespace ris_ktx2_wasm

EMSCRIPTEN_BINDINGS(ris_ktx2_module)
{
    // -----------------------------------------------------------------------
    // Enums
    // -----------------------------------------------------------------------
    emscripten::enum_<ris_ktx2::KtxErrorCode>("KtxErrorCode")
        .value("SUCCESS", ris_ktx2::KtxErrorCode::SUCCESS)
        .value("FILE_DATA_ERROR", ris_ktx2::KtxErrorCode::FILE_DATA_ERROR)
        .value("FILE_IS_PIPE", ris_ktx2::KtxErrorCode::FILE_IS_PIPE)
        .value("FILE_OPEN_FAILED", ris_ktx2::KtxErrorCode::FILE_OPEN_FAILED)
        .value("FILE_OVERFLOW", ris_ktx2::KtxErrorCode::FILE_OVERFLOW)
        .value("FILE_READ_ERROR", ris_ktx2::KtxErrorCode::FILE_READ_ERROR)
        .value("FILE_SEEK_ERROR", ris_ktx2::KtxErrorCode::FILE_SEEK_ERROR)
        .value("FILE_UNEXPECTED_EOF", ris_ktx2::KtxErrorCode::FILE_UNEXPECTED_EOF)
        .value("FILE_WRITE_ERROR", ris_ktx2::KtxErrorCode::FILE_WRITE_ERROR)
        .value("GL_ERROR", ris_ktx2::KtxErrorCode::GL_ERROR)
        .value("INVALID_OPERATION", ris_ktx2::KtxErrorCode::INVALID_OPERATION)
        .value("INVALID_VALUE", ris_ktx2::KtxErrorCode::INVALID_VALUE)
        .value("NOT_FOUND", ris_ktx2::KtxErrorCode::NOT_FOUND)
        .value("OUT_OF_MEMORY", ris_ktx2::KtxErrorCode::OUT_OF_MEMORY)
        .value("TRANSCODE_FAILED", ris_ktx2::KtxErrorCode::TRANSCODE_FAILED)
        .value("UNKNOWN_FILE_FORMAT", ris_ktx2::KtxErrorCode::UNKNOWN_FILE_FORMAT)
        .value("UNSUPPORTED_TEXTURE_TYPE", ris_ktx2::KtxErrorCode::UNSUPPORTED_TEXTURE_TYPE)
        .value("UNSUPPORTED_FEATURE", ris_ktx2::KtxErrorCode::UNSUPPORTED_FEATURE)
        .value("LIBRARY_NOT_LINKED", ris_ktx2::KtxErrorCode::LIBRARY_NOT_LINKED)
        .value("DECOMPRESS_LENGTH_ERROR", ris_ktx2::KtxErrorCode::DECOMPRESS_LENGTH_ERROR)
        .value("DECOMPRESS_CHECKSUM_ERROR", ris_ktx2::KtxErrorCode::DECOMPRESS_CHECKSUM_ERROR)
        .value("ERROR_MAX_ENUM", ris_ktx2::KtxErrorCode::ERROR_MAX_ENUM);

    emscripten::enum_<ris_ktx2::TextureCreateFlags>("TextureCreateFlags")
        .value("NO_FLAGS", ris_ktx2::TextureCreateFlags::NO_FLAGS)
        .value("LOAD_IMAGE_DATA", ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA)
        .value("RAW_KV_DATA", ris_ktx2::TextureCreateFlags::RAW_KV_DATA)
        .value("SKIP_KV_DATA", ris_ktx2::TextureCreateFlags::SKIP_KV_DATA)
        .value("CHECK_GLTF_BASISU", ris_ktx2::TextureCreateFlags::CHECK_GLTF_BASISU);

    emscripten::enum_<ris_ktx2::TextureCreateStorage>("TextureCreateStorage")
        .value("NO_STORAGE", ris_ktx2::TextureCreateStorage::NO_STORAGE)
        .value("ALLOC_STORAGE", ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);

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
        .value("ASTC_4X4_RGBA", ris_ktx2::TranscodeFormat::ASTC_4X4_RGBA)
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
        .value("NO_SELECTION", ris_ktx2::TranscodeFormat::NO_SELECTION)
        .value("BC7_M6_RGB", ris_ktx2::TranscodeFormat::BC7_M6_RGB)
        .value("BC7_M5_RGBA", ris_ktx2::TranscodeFormat::BC7_M5_RGBA);

    emscripten::enum_<ris_ktx2::TranscodeFlags>("TranscodeFlags")
        .value("NONE", ris_ktx2::TranscodeFlags::NONE)
        .value("PVRTC_DECODE_TO_NEXT_POW2", ris_ktx2::TranscodeFlags::PVRTC_DECODE_TO_NEXT_POW2)
        .value("TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS", ris_ktx2::TranscodeFlags::TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS)
        .value("HIGH_QUALITY", ris_ktx2::TranscodeFlags::HIGH_QUALITY);

    emscripten::enum_<ris_ktx2::UastcFlags>("UastcFlags")
        .value("LEVEL_FASTEST", ris_ktx2::UastcFlags::LEVEL_FASTEST)
        .value("LEVEL_FASTER", ris_ktx2::UastcFlags::LEVEL_FASTER)
        .value("LEVEL_DEFAULT", ris_ktx2::UastcFlags::LEVEL_DEFAULT)
        .value("LEVEL_SLOWER", ris_ktx2::UastcFlags::LEVEL_SLOWER)
        .value("LEVEL_VERY_SLOW", ris_ktx2::UastcFlags::LEVEL_VERY_SLOW)
        .value("MAX_LEVEL", ris_ktx2::UastcFlags::MAX_LEVEL)
        .value("LEVEL_MASK", ris_ktx2::UastcFlags::LEVEL_MASK)
        .value("FAVOR_UASTC_ERROR", ris_ktx2::UastcFlags::FAVOR_UASTC_ERROR)
        .value("FAVOR_BC7_ERROR", ris_ktx2::UastcFlags::FAVOR_BC7_ERROR)
        .value("ETC1_FASTER_HINTS", ris_ktx2::UastcFlags::ETC1_FASTER_HINTS)
        .value("ETC1_FASTEST_HINTS", ris_ktx2::UastcFlags::ETC1_FASTEST_HINTS)
        .value("ETC1_DISABLE_FLIP_AND_INDIVIDUAL", ris_ktx2::UastcFlags::ETC1_DISABLE_FLIP_AND_INDIVIDUAL);

    emscripten::enum_<ris_ktx2::SupercompressionScheme>("SupercompressionScheme")
        .value("NONE", ris_ktx2::SupercompressionScheme::NONE)
        .value("BASIS_LZ", ris_ktx2::SupercompressionScheme::BASIS_LZ)
        .value("ZSTD", ris_ktx2::SupercompressionScheme::ZSTD)
        .value("ZLIB", ris_ktx2::SupercompressionScheme::ZLIB)
        .value("BEGIN_RANGE", ris_ktx2::SupercompressionScheme::BEGIN_RANGE)
        .value("END_RANGE", ris_ktx2::SupercompressionScheme::END_RANGE)
        .value("BEGIN_VENDOR_RANGE", ris_ktx2::SupercompressionScheme::BEGIN_VENDOR_RANGE)
        .value("END_VENDOR_RANGE", ris_ktx2::SupercompressionScheme::END_VENDOR_RANGE)
        .value("BEGIN_RESERVED", ris_ktx2::SupercompressionScheme::BEGIN_RESERVED);

    emscripten::enum_<ris_ktx2::ColorModel>("ColorModel")
        .value("UNSPECIFIED", ris_ktx2::ColorModel::UNSPECIFIED)
        .value("RGB_SDA", ris_ktx2::ColorModel::RGB_SDA)
        .value("YUV_SDA", ris_ktx2::ColorModel::YUV_SDA)
        .value("YIQ_SDA", ris_ktx2::ColorModel::YIQ_SDA)
        .value("LAB_SDA", ris_ktx2::ColorModel::LAB_SDA)
        .value("CMYKA", ris_ktx2::ColorModel::CMYKA)
        .value("XYZW", ris_ktx2::ColorModel::XYZW)
        .value("HSVA_ANG", ris_ktx2::ColorModel::HSVA_ANG)
        .value("HSLA_ANG", ris_ktx2::ColorModel::HSLA_ANG)
        .value("HSVA_HEX", ris_ktx2::ColorModel::HSVA_HEX)
        .value("HSLA_HEX", ris_ktx2::ColorModel::HSLA_HEX)
        .value("YCGCOA", ris_ktx2::ColorModel::YCGCOA)
        .value("YCCBCCRC", ris_ktx2::ColorModel::YCCBCCRC)
        .value("ICTCP", ris_ktx2::ColorModel::ICTCP)
        .value("CIE_XYZ", ris_ktx2::ColorModel::CIE_XYZ)
        .value("CIE_XYY", ris_ktx2::ColorModel::CIE_XYY)
        .value("DXT1A", ris_ktx2::ColorModel::DXT1A)
        .value("BC1A", ris_ktx2::ColorModel::BC1A)
        .value("DXT2", ris_ktx2::ColorModel::DXT2)
        .value("DXT3", ris_ktx2::ColorModel::DXT3)
        .value("BC2", ris_ktx2::ColorModel::BC2)
        .value("DXT4", ris_ktx2::ColorModel::DXT4)
        .value("DXT5", ris_ktx2::ColorModel::DXT5)
        .value("BC3", ris_ktx2::ColorModel::BC3)
        .value("ATI1N", ris_ktx2::ColorModel::ATI1N)
        .value("DXT5A", ris_ktx2::ColorModel::DXT5A)
        .value("BC4", ris_ktx2::ColorModel::BC4)
        .value("ATI2N_XY", ris_ktx2::ColorModel::ATI2N_XY)
        .value("DXN", ris_ktx2::ColorModel::DXN)
        .value("BC5", ris_ktx2::ColorModel::BC5)
        .value("BC6H", ris_ktx2::ColorModel::BC6H)
        .value("BC7", ris_ktx2::ColorModel::BC7)
        .value("ETC1", ris_ktx2::ColorModel::ETC1)
        .value("ETC2", ris_ktx2::ColorModel::ETC2)
        .value("ASTC", ris_ktx2::ColorModel::ASTC)
        .value("ETC1S", ris_ktx2::ColorModel::ETC1S)
        .value("PVRTC", ris_ktx2::ColorModel::PVRTC)
        .value("PVRTC2", ris_ktx2::ColorModel::PVRTC2)
        .value("UASTC", ris_ktx2::ColorModel::UASTC)
        .value("MAX", ris_ktx2::ColorModel::MAX);

    emscripten::enum_<ris_ktx2::TransferFunction>("TransferFunction")
        .value("UNSPECIFIED", ris_ktx2::TransferFunction::UNSPECIFIED)
        .value("LINEAR", ris_ktx2::TransferFunction::LINEAR)
        .value("SRGB", ris_ktx2::TransferFunction::SRGB)
        .value("SRGB_EOTF", ris_ktx2::TransferFunction::SRGB_EOTF)
        .value("SCRGB", ris_ktx2::TransferFunction::SCRGB)
        .value("SCRGB_EOTF", ris_ktx2::TransferFunction::SCRGB_EOTF)
        .value("ITU", ris_ktx2::TransferFunction::ITU)
        .value("ITU_OETF", ris_ktx2::TransferFunction::ITU_OETF)
        .value("BT601", ris_ktx2::TransferFunction::BT601)
        .value("BT601_OETF", ris_ktx2::TransferFunction::BT601_OETF)
        .value("BT709", ris_ktx2::TransferFunction::BT709)
        .value("BT709_OETF", ris_ktx2::TransferFunction::BT709_OETF)
        .value("BT2020", ris_ktx2::TransferFunction::BT2020)
        .value("BT2020_OETF", ris_ktx2::TransferFunction::BT2020_OETF)
        .value("SMTPE170M", ris_ktx2::TransferFunction::SMTPE170M)
        .value("SMTPE170M_OETF", ris_ktx2::TransferFunction::SMTPE170M_OETF)
        .value("SMTPE170M_EOTF", ris_ktx2::TransferFunction::SMTPE170M_EOTF)
        .value("NTSC", ris_ktx2::TransferFunction::NTSC)
        .value("NTSC_EOTF", ris_ktx2::TransferFunction::NTSC_EOTF)
        .value("SLOG", ris_ktx2::TransferFunction::SLOG)
        .value("SLOG_OETF", ris_ktx2::TransferFunction::SLOG_OETF)
        .value("SLOG2", ris_ktx2::TransferFunction::SLOG2)
        .value("SLOG2_OETF", ris_ktx2::TransferFunction::SLOG2_OETF)
        .value("BT1886", ris_ktx2::TransferFunction::BT1886)
        .value("BT1886_EOTF", ris_ktx2::TransferFunction::BT1886_EOTF)
        .value("HLG_OETF", ris_ktx2::TransferFunction::HLG_OETF)
        .value("HLG_EOTF", ris_ktx2::TransferFunction::HLG_EOTF)
        .value("PQ_EOTF", ris_ktx2::TransferFunction::PQ_EOTF)
        .value("PQ_OETF", ris_ktx2::TransferFunction::PQ_OETF)
        .value("DCI_P3", ris_ktx2::TransferFunction::DCI_P3)
        .value("DCI_P3_EOTF", ris_ktx2::TransferFunction::DCI_P3_EOTF)
        .value("PAL_OETF", ris_ktx2::TransferFunction::PAL_OETF)
        .value("PAL625_EOTF", ris_ktx2::TransferFunction::PAL625_EOTF)
        .value("ST240", ris_ktx2::TransferFunction::ST240)
        .value("ST240_OETF", ris_ktx2::TransferFunction::ST240_OETF)
        .value("ST240_EOTF", ris_ktx2::TransferFunction::ST240_EOTF)
        .value("ACESCC", ris_ktx2::TransferFunction::ACESCC)
        .value("ACESCC_OETF", ris_ktx2::TransferFunction::ACESCC_OETF)
        .value("ACESCCT", ris_ktx2::TransferFunction::ACESCCT)
        .value("ACESCCT_OETF", ris_ktx2::TransferFunction::ACESCCT_OETF)
        .value("ADOBE_RGB", ris_ktx2::TransferFunction::ADOBE_RGB)
        .value("ADOBE_RGB_EOTF", ris_ktx2::TransferFunction::ADOBE_RGB_EOTF)
        .value("HLG_UNNORMALIZED_OETF", ris_ktx2::TransferFunction::HLG_UNNORMALIZED_OETF)
        .value("MAX", ris_ktx2::TransferFunction::MAX);

    emscripten::enum_<ris_ktx2::AstcEncoderMode>("AstcEncoderMode")
        .value("DEFAULT", ris_ktx2::AstcEncoderMode::DEFAULT)
        .value("LDR", ris_ktx2::AstcEncoderMode::LDR)
        .value("HDR", ris_ktx2::AstcEncoderMode::HDR)
        .value("MAX", ris_ktx2::AstcEncoderMode::MAX);

    emscripten::enum_<ris_ktx2::Primaries>("Primaries")
        .value("UNSPECIFIED", ris_ktx2::Primaries::UNSPECIFIED)
        .value("BT709", ris_ktx2::Primaries::BT709)
        .value("SRGB", ris_ktx2::Primaries::SRGB)
        .value("BT601_EBU", ris_ktx2::Primaries::BT601_EBU)
        .value("BT601_SMPTE", ris_ktx2::Primaries::BT601_SMPTE)
        .value("BT2020", ris_ktx2::Primaries::BT2020)
        .value("BT2100", ris_ktx2::Primaries::BT2100)
        .value("CIE_XYZ", ris_ktx2::Primaries::CIE_XYZ)
        .value("ACES", ris_ktx2::Primaries::ACES)
        .value("ACESCC", ris_ktx2::Primaries::ACESCC)
        .value("NTSC1953", ris_ktx2::Primaries::NTSC1953)
        .value("PAL525", ris_ktx2::Primaries::PAL525)
        .value("DISPLAY_P3", ris_ktx2::Primaries::DISPLAY_P3)
        .value("ADOBE_RGB", ris_ktx2::Primaries::ADOBE_RGB)
        .value("MAX", ris_ktx2::Primaries::MAX);

    // -----------------------------------------------------------------------
    // Structs
    // -----------------------------------------------------------------------
    emscripten::value_object<ris_ktx2_wasm::ImageOffsetResult>("ImageOffsetResult")
        .field("error", &ris_ktx2_wasm::ImageOffsetResult::error)
        .field("offset", &ris_ktx2_wasm::ImageOffsetResult::offset);

    emscripten::class_<ris_ktx2::TextureCreateInfo>("TextureCreateInfo")
        .constructor<>()
        .property("vkFormat", &ris_ktx2_wasm::getCreateInfoVkFormat, &ris_ktx2_wasm::setCreateInfoVkFormat)
        .property("baseWidth", &ris_ktx2::TextureCreateInfo::baseWidth)
        .property("baseHeight", &ris_ktx2::TextureCreateInfo::baseHeight)
        .property("baseDepth", &ris_ktx2::TextureCreateInfo::baseDepth)
        .property("numDimensions", &ris_ktx2::TextureCreateInfo::numDimensions)
        .property("numLevels", &ris_ktx2::TextureCreateInfo::numLevels)
        .property("numLayers", &ris_ktx2::TextureCreateInfo::numLayers)
        .property("numFaces", &ris_ktx2::TextureCreateInfo::numFaces)
        .property("isArray", &ris_ktx2::TextureCreateInfo::isArray)
        .property("isCubemap", &ris_ktx2_wasm::getCreateInfoIsCubemap, &ris_ktx2_wasm::setCreateInfoIsCubemap)
        .property("generateMipmaps", &ris_ktx2::TextureCreateInfo::generateMipmaps);

    emscripten::class_<ris_ktx2::AstcParams>("AstcParams")
        .constructor<>()
        .property("qualityLevel", &ris_ktx2_wasm::getAstcQualityLevel, &ris_ktx2_wasm::setAstcQualityLevel)
        .property("verbose", &ris_ktx2::AstcParams::verbose)
        .property("blockDimension", &ris_ktx2_wasm::getAstcBlockDimension, &ris_ktx2_wasm::setAstcBlockDimension)
        .property("inputSwizzle", &ris_ktx2_wasm::getAstcInputSwizzle, &ris_ktx2_wasm::setAstcInputSwizzle)
        .property("mode", &ris_ktx2::AstcParams::mode)
        .property("normalMap", &ris_ktx2::AstcParams::normalMap)
        .property("threadCount", &ris_ktx2::AstcParams::threadCount)
        .property("perceptual", &ris_ktx2::AstcParams::perceptual);

    emscripten::class_<ris_ktx2::BasisParams>("BasisParams")
        .constructor<>()
        .property("compressionLevel", &ris_ktx2::BasisParams::compressionLevel)
        .property("qualityLevel", &ris_ktx2::BasisParams::qualityLevel)
        .property("normalMap", &ris_ktx2::BasisParams::normalMap)
        .property("threadCount", &ris_ktx2::BasisParams::threadCount)
        .property("uastc", &ris_ktx2::BasisParams::uastc)
        .property("uastcFlags", &ris_ktx2_wasm::getBasisUastcFlags, &ris_ktx2_wasm::setBasisUastcFlags)
        .property("uastcRDO", &ris_ktx2::BasisParams::uastcRDO)
        .property("uastcRDOQualityScalar", &ris_ktx2::BasisParams::uastcRDOQualityScalar)
        .property("verbose", &ris_ktx2::BasisParams::verbose)
        .property("inputSwizzle", &ris_ktx2_wasm::getBasisInputSwizzle, &ris_ktx2_wasm::setBasisInputSwizzle)
        .property("maxEndpoints", &ris_ktx2::BasisParams::maxEndpoints)
        .property("endpointRDOThreshold", &ris_ktx2::BasisParams::endpointRDOThreshold)
        .property("maxSelectors", &ris_ktx2::BasisParams::maxSelectors)
        .property("selectorRDOThreshold", &ris_ktx2::BasisParams::selectorRDOThreshold)
        .property("noEndpointRDO", &ris_ktx2::BasisParams::noEndpointRDO)
        .property("noSelectorRDO", &ris_ktx2::BasisParams::noSelectorRDO)
        .property("separateRGToRGB_A", &ris_ktx2::BasisParams::separateRGToRGB_A)
        .property("preSwizzle", &ris_ktx2::BasisParams::preSwizzle)
        .property("uastcRDODictSize", &ris_ktx2::BasisParams::uastcRDODictSize)
        .property("uastcRDOMaxSmoothBlockErrorScale", &ris_ktx2::BasisParams::uastcRDOMaxSmoothBlockErrorScale)
        .property("uastcRDOMaxSmoothBlockStdDev", &ris_ktx2::BasisParams::uastcRDOMaxSmoothBlockStdDev)
        .property("uastcRDODontFavorSimplerModes", &ris_ktx2::BasisParams::uastcRDODontFavorSimplerModes)
        .property("uastcRDONoMultithreading", &ris_ktx2::BasisParams::uastcRDONoMultithreading);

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
        .function("isValid", &ris_ktx2::Ktx2Texture::isValid)
        .function("getLastError", &ris_ktx2::Ktx2Texture::getLastError)
        .function("getWidth", &ris_ktx2::Ktx2Texture::getWidth)
        .function("getHeight", &ris_ktx2::Ktx2Texture::getHeight)
        .function("getDepth", &ris_ktx2::Ktx2Texture::getDepth)
        .function("getNumDimensions", &ris_ktx2::Ktx2Texture::getNumDimensions)
        .function("getNumLevels", &ris_ktx2::Ktx2Texture::getNumLevels)
        .function("getNumLayers", &ris_ktx2::Ktx2Texture::getNumLayers)
        .function("getNumFaces", &ris_ktx2::Ktx2Texture::getNumFaces)
        .function("getVkFormat", &ris_ktx2_wasm::getTextureVkFormat)
        .function("getSupercompressionScheme", &ris_ktx2::Ktx2Texture::getSupercompressionScheme)
        .function("getColorModel", &ris_ktx2::Ktx2Texture::getColorModel)
        .function("getTransferFunction", &ris_ktx2::Ktx2Texture::getTransferFunction)
        .function("getPrimaries", &ris_ktx2::Ktx2Texture::getPrimaries)
        .function("setTransferFunction", &ris_ktx2::Ktx2Texture::setTransferFunction)
        .function("setPrimaries", &ris_ktx2::Ktx2Texture::setPrimaries)
        .function("isArray", &ris_ktx2::Ktx2Texture::isArray)
        .function("isCubemap", &ris_ktx2::Ktx2Texture::isCubemap)
        .function("isCompressed", &ris_ktx2::Ktx2Texture::isCompressed)
        .function("getGenerateMipmaps", &ris_ktx2::Ktx2Texture::getGenerateMipmaps)
        .function("needsTranscoding", &ris_ktx2::Ktx2Texture::needsTranscoding)
        .function("getDataSize", &ris_ktx2::Ktx2Texture::getDataSize)
        .function("getDataSizeUncompressed", &ris_ktx2::Ktx2Texture::getDataSizeUncompressed)
        .function("loadImageData", &ris_ktx2_wasm::loadTextureImageData)
        .function("loadDeflatedImageData", &ris_ktx2_wasm::loadTextureDeflatedImageData)
        .function("getData", &ris_ktx2_wasm::getTextureData)
        .function("getImage", &ris_ktx2_wasm::getTextureImage)
        .function("getImageOffset", &ris_ktx2_wasm::getTextureImageOffset)
        .function("getImageSize", &ris_ktx2::Ktx2Texture::getImageSize)
        .function("getLevelSize", &ris_ktx2::Ktx2Texture::getLevelSize)
        .function("getRowPitch", &ris_ktx2::Ktx2Texture::getRowPitch)
        .function("getElementSize", &ris_ktx2::Ktx2Texture::getElementSize)
        .function("getPremultipliedAlpha", &ris_ktx2::Ktx2Texture::getPremultipliedAlpha)
        .function("getNumComponents", &ris_ktx2::Ktx2Texture::getNumComponents)
        .function("getComponentInfo", &ris_ktx2_wasm::getTextureComponentInfo)
        .function("getDfd", &ris_ktx2_wasm::getTextureDfd)
        .function("getDfdSize", &ris_ktx2::Ktx2Texture::getDfdSize)
        .function("getOrientation", &ris_ktx2_wasm::getTextureOrientation)
        .function("setImageFromMemory", &ris_ktx2_wasm::setTextureImageFromMemory)
        .function("writeToMemory", &ris_ktx2_wasm::writeTextureToMemory)
        .function("transcodeBasis", &ris_ktx2_wasm::transcodeBasisDefault)
        .function("transcodeBasis", &ris_ktx2_wasm::transcodeBasisWithFlags)
        .function("compressBasis", &ris_ktx2::Ktx2Texture::compressBasis)
        .function("compressBasisEx", &ris_ktx2::Ktx2Texture::compressBasisEx)
        .function("compressAstc", &ris_ktx2::Ktx2Texture::compressAstc)
        .function("compressAstcEx", &ris_ktx2::Ktx2Texture::compressAstcEx)
        .function("decodeAstc", &ris_ktx2::Ktx2Texture::decodeAstc)
        .function("deflateZstd", &ris_ktx2::Ktx2Texture::deflateZstd)
        .function("deflateZlib", &ris_ktx2::Ktx2Texture::deflateZlib)
        .function("convertCompact", &ris_ktx2_wasm::convertTextureCompact)
        .function("createCopy", &ris_ktx2_wasm::createTextureCopy)
        .function("addKVPairString", &ris_ktx2_wasm::addTextureKVPairString)
        .function("addKVPair", &ris_ktx2_wasm::addTextureKVPair)
        .function("deleteKVPair", &ris_ktx2_wasm::deleteTextureKVPair)
        .function("findValue", &ris_ktx2_wasm::findTextureValue)
        .function("getKVPairCount", &ris_ktx2::Ktx2Texture::getKVPairCount)
        .function("getKVPair", &ris_ktx2_wasm::getTextureKVPair)
        .function("getKVData", &ris_ktx2_wasm::getTextureKVData)
        .function("getKVDataLen", &ris_ktx2::Ktx2Texture::getKVDataLen)
        .function("reset", static_cast<void (ris_ktx2::Ktx2Texture::*)() noexcept>(&ris_ktx2::Ktx2Texture::reset));

    // -----------------------------------------------------------------------
    // Free functions
    // -----------------------------------------------------------------------
    emscripten::function("errorString", &ris_ktx2_wasm::getErrorString);
    emscripten::function("enableLogging", &ris_ktx2_wasm::enableConsoleLogging);
    emscripten::function("isLoggingEnabled", &ris_ktx2::isLoggingEnabled);
}

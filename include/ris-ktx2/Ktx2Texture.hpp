#pragma once

/**
 * @file Ktx2Texture.hpp
 * @brief C++ RAII wrapper around Khronos libktx ktxTexture2.
 */

#include <ktx.h>
#include <vulkan/vulkan.h>
#include <stddef.h>
#include <stdint.h>
#include "../macros.hpp"
#include "../ris_ktxFormatInfo.hpp"
#include "AstcParams.hpp"
#include "BasisParams.hpp"
#include "ColorModel.hpp"
#include "Primaries.hpp"
#include "SupercompressionScheme.hpp"
#include "TextureCreateFlags.hpp"
#include "TextureCreateInfo.hpp"
#include "TextureCreateStorage.hpp"
#include "TransferFunction.hpp"
#include "TranscodeFlags.hpp"
#include "TranscodeFormat.hpp"
#include "UastcFlags.hpp"
#include "KtxErrorCode.hpp"

// Forward declarations for the friend upload functions (defined in webgpu.h and ktxvulkan.h).
struct WGPUDeviceImpl;
struct WGPUQueueImpl;
struct WGPUTextureImpl;
struct ktxVulkanDeviceInfo;
struct ktxVulkanTexture;

namespace ris_ktx2
{

/**
 * @brief Move-only RAII wrapper owning a libktx ktxTexture2 handle.
 *
 * Fallible methods return KtxErrorCode rather than throwing exceptions.
 * The owned ktxTexture2 is destroyed automatically when the Ktx2Texture is destroyed or reset.
 */
class API_EXPORT Ktx2Texture
{
public:
    /** @brief Construct an empty (invalid) texture wrapper. */
    Ktx2Texture() noexcept = default;

    /**
     * @brief Load a KTX2 texture from a file.
     *
     * Does not throw: on failure the texture stays empty, isValid() returns false and getLastError() returns the error.
     *
     * @param filePath Path to the .ktx2 file.
     * @param createFlags Creation flags. Default TextureCreateFlags::LOAD_IMAGE_DATA.
     */
    explicit Ktx2Texture(const char* filePath, TextureCreateFlags createFlags = TextureCreateFlags::LOAD_IMAGE_DATA);

    /**
     * @brief Create a new KTX2 texture.
     *
     * Does not throw: on failure the texture stays empty, isValid() returns false and getLastError() returns the error.
     *
     * @param createInfo Ktx2Texture dimensions, format and layout.
     * @param storageAllocation Whether to allocate image storage. Default TextureCreateStorage::ALLOC_STORAGE.
     */
    explicit Ktx2Texture(const TextureCreateInfo& createInfo, TextureCreateStorage storageAllocation = TextureCreateStorage::ALLOC_STORAGE);

    /**
     * @brief Load a KTX2 texture from the bytes of a .ktx2 file in memory.
     *
     * The bytes are only read during the call. Does not throw: on failure the texture stays empty,
     * isValid() returns false and getLastError() returns the error.
     *
     * @param bytes KTX2 file bytes.
     * @param size Number of bytes.
     * @param createFlags Creation flags. Default TextureCreateFlags::LOAD_IMAGE_DATA.
     */
    Ktx2Texture(const uint8_t* bytes, size_t size, TextureCreateFlags createFlags = TextureCreateFlags::LOAD_IMAGE_DATA);

    /** @brief Destroy the owned ktxTexture2 handle if valid. */
    ~Ktx2Texture();

    Ktx2Texture(const Ktx2Texture&) = delete;
    Ktx2Texture& operator=(const Ktx2Texture&) = delete;

    /**
     * @brief Move-construct by transferring ownership from @p other.
     * @param other Source texture; left empty after the move.
     */
    Ktx2Texture(Ktx2Texture&& other) noexcept;

    /**
     * @brief Move-assign by destroying any currently owned handle and taking ownership from @p other.
     * @param other Source texture; left empty after the move.
     * @return Reference to this texture.
     */
    Ktx2Texture& operator=(Ktx2Texture&& other) noexcept;

    /**
     * @brief Check whether this wrapper currently owns a non-null ktxTexture2 handle.
     * @return True if valid, false if empty.
     */
    bool isValid() const noexcept;

    /**
     * @brief Boolean conversion equivalent to isValid().
     * @return True if valid, false if empty.
     */
    explicit operator bool() const noexcept;

    /**
     * @brief Return the error code of the constructor that created this texture (KtxErrorCode::SUCCESS if it succeeded).
     */
    KtxErrorCode getLastError() const noexcept;

    /**
     * @brief Destroy the owned texture and leave this wrapper empty.
     * @note AI-generated documentation.
     */
    void reset() noexcept;

    // -----------------------------------------------------------------------
    // Creation
    // -----------------------------------------------------------------------

    /**
     * @brief Create a deep copy of this texture.
     * @param outTexture Receives the copied texture on success (reset on failure).
     * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if this texture is empty, or another KtxErrorCode.
     * @note AI-generated documentation.
     */
    KtxErrorCode createCopy(Ktx2Texture& outTexture) const;

    // -----------------------------------------------------------------------
    // File & Memory I/O
    // -----------------------------------------------------------------------

    /**
     * @brief Write this texture to a .ktx2 file on disk.
     * @param dstname Destination file path.
     * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if empty or @p dstname is null, or another KtxErrorCode.
     * @note AI-generated documentation.
     */
    KtxErrorCode writeToNamedFile(const char* dstname) const;

    /**
     * @brief Serialize this texture into a newly allocated memory buffer.
     *
     * Free the returned buffer with Ktx2Texture::freeMemory().
     *
     * @param bytes Receives the allocated buffer pointer.
     * @param size Receives the buffer size in bytes.
     * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if empty or an output pointer is null, or another KtxErrorCode.
     * @note AI-generated documentation.
     */
    KtxErrorCode writeToMemory(uint8_t** bytes, size_t* size) const;

    /**
     * @brief Free a buffer returned by writeToMemory().
     * @param bytes Pointer returned by writeToMemory(), or nullptr.
     * @note AI-generated documentation.
     */
    static void freeMemory(uint8_t* bytes);

    // -----------------------------------------------------------------------
    // Image Data, Compression, Transcoding & Conversion
    // -----------------------------------------------------------------------

    /**
     * @brief Copy raw image bytes into a specific mip level, array layer, and face/slice.
     * @param level Mip level index (0 = base).
     * @param layer Array layer index.
     * @param faceSlice Cubemap face or 3D depth slice index.
     * @param src Pointer to source pixel/block data.
     * @param srcSize Size of @p src in bytes.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode setImageFromMemory(
        uint32_t level,
        uint32_t layer,
        uint32_t faceSlice,
        const uint8_t* src,
        size_t srcSize);

    /**
     * @brief Compress this texture with Basis Universal (ETC1S) using a quality level.
     * @param quality Quality level in [1, 255] (0 uses libktx default).
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode compressBasis(uint32_t quality);

    /**
     * @brief Compress this texture with Basis Universal (ETC1S or UASTC) using extended parameters.
     * @param params Basis Universal encoder settings.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode compressBasisEx(const BasisParams& params);

    /**
     * @brief Compress this texture with ASTC using a quality level.
     * @param quality ASTC quality level.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode compressAstc(uint32_t quality);

    /**
     * @brief Compress this texture with ASTC using extended parameters.
     * @param params ASTC encoder settings.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode compressAstcEx(const AstcParams& params);

    /**
     * @brief Transcode Basis Universal data in this texture to a target GPU/uncompressed format.
     * @param fmt Target transcode format.
     * @param transcodeFlags Optional libktx transcode flags.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode transcodeBasis(TranscodeFormat fmt, TranscodeFlags transcodeFlags = TranscodeFlags::NONE);

    /**
     * @brief Decode an ASTC-compressed texture to uncompressed RGBA8 in place.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode decodeAstc();

    /**
     * @brief Convert an uncompressed RGBA8 texture into a new 16-bit compact packed-format texture.
     *
     * Supported target formats: VK_FORMAT_R4G4B4A4_UNORM_PACK16, VK_FORMAT_R5G6B5_UNORM_PACK16,
     * VK_FORMAT_R5G5B5A1_UNORM_PACK16. Does not mutate this texture.
     *
     * @param vkFormat Target compact VkFormat.
     * @param outTexture Receives the newly created compact texture on success (reset on failure).
     * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE for unsupported format or empty texture,
     *         KtxErrorCode::INVALID_OPERATION if not uncompressed RGBA8, or another KtxErrorCode.
     * @note AI-generated documentation.
     */
    KtxErrorCode convertCompact(VkFormat vkFormat, Ktx2Texture& outTexture) const;

    /**
     * @brief Apply ZLIB supercompression to this texture.
     * @param level ZLIB compression level (1-9).
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode deflateZlib(uint32_t level);

    /**
     * @brief Apply Zstandard supercompression to this texture.
     * @param level Zstd compression level (1-22).
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode deflateZstd(uint32_t level);

    // -----------------------------------------------------------------------
    // Queries
    // -----------------------------------------------------------------------

    /** @brief Return base mip width in texels, or 0 if empty. @note AI-generated documentation. */
    uint32_t getWidth() const;

    /** @brief Return base mip height in texels, or 0 if empty. @note AI-generated documentation. */
    uint32_t getHeight() const;

    /** @brief Return base mip depth in texels, or 0 if empty. @note AI-generated documentation. */
    uint32_t getDepth() const;

    /** @brief Return number of texture dimensions (1, 2, or 3), or 0 if empty. @note AI-generated documentation. */
    uint32_t getNumDimensions() const;

    /** @brief Return true if the texture uses a block-compressed format. @note AI-generated documentation. */
    bool isCompressed() const;

    /** @brief Return true if mipmaps are marked to be generated on upload. @note AI-generated documentation. */
    bool getGenerateMipmaps() const;

    /** @brief Return total size of the texture's image data buffer in bytes, or 0 if empty. @note AI-generated documentation. */
    size_t getDataSize() const;

    /** @brief Return the uncompressed size of the texture's image data in bytes, or 0 if empty. @note AI-generated documentation. */
    size_t getDataSizeUncompressed() const;

    /**
     * @brief Load image data from the texture's underlying stream (deferred loading).
     *
     * Pass @p buffer = nullptr and @p bufferSize = 0 to load into the texture's internal storage,
     * or pass a caller-allocated buffer of at least getDataSize() bytes.
     *
     * @param buffer     Destination buffer, or nullptr to allocate internal storage.
     * @param bufferSize Size of @p buffer in bytes, or 0 when @p buffer is nullptr.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode loadImageData(uint8_t* buffer = nullptr, size_t bufferSize = 0);

    /**
     * @brief Load deflated (supercompressed) image data without inflating.
     *
     * Intended for specialized inspection or testing scenarios; most callers should use loadImageData().
     *
     * @param buffer     Destination buffer, or nullptr to allocate internal storage.
     * @param bufferSize Size of @p buffer in bytes, or 0 when @p buffer is nullptr.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode loadDeflatedImageData(uint8_t* buffer = nullptr, size_t bufferSize = 0);

    /** @brief Return raw pointer to the texture's image data (pData), or nullptr if empty. @note AI-generated documentation. */
    unsigned char* getPData() const;

    /** @brief Return number of mip levels, or 0 if empty. @note AI-generated documentation. */
    uint32_t getNumLevels() const;

    /** @brief Return number of array layers, or 0 if empty. @note AI-generated documentation. */
    uint32_t getNumLayers() const;

    /** @brief Return true if this is an array texture. @note AI-generated documentation. */
    bool isArray() const;

    /** @brief Return number of faces (6 for cubemaps, 1 otherwise), or 0 if empty. @note AI-generated documentation. */
    uint32_t getNumFaces() const;

    /** @brief Return true if this is a cubemap texture. @note AI-generated documentation. */
    bool isCubemap() const;

    /** @brief Return row pitch in bytes for @p level, or 0 if empty. @note AI-generated documentation. */
    uint32_t getRowPitch(uint32_t level) const;

    /**
     * @brief Return the size in bytes of an elements of a texture's images.
     * For uncompressed textures an element is one texel. For compressed textures it is one block.
     **/
    uint32_t getElementSize() const;

    /** @brief Return the texture's VkFormat, or VK_FORMAT_UNDEFINED if empty. @note AI-generated documentation. */
    VkFormat getVkFormat() const;

    /** @brief Return pointer to image data via ktxTexture_GetData(), or nullptr if empty. @note AI-generated documentation. */
    uint8_t* getData() const;

    /** @brief Return true if this texture requires Basis Universal transcoding before upload. @note AI-generated documentation. */
    bool needsTranscoding() const;

    /** @brief Return size in bytes of one image slice at @p level, or 0 if empty. @note AI-generated documentation. */
    size_t getImageSize(uint32_t level) const;

    /**
    * @brief Calculate & return the size in bytes of all the images in the specified mip level.
    * For arrays, this is the size of all layers in the level, for cubemaps, the size of all faces in the level and for 3D textures, the size of all depth slices in the level.
    * @param The level of interest.
    **/
    size_t getLevelSize(uint32_t level) const;

    /** @brief Return the texture's supercompression scheme, or KTX_SS_NONE if empty. @note AI-generated documentation. */
    SupercompressionScheme getSupercompressionScheme() const;

    /** @brief Get the byte offset of an image slice within getData(). @note AI-generated documentation. */
    KtxErrorCode getImageOffset(uint32_t level, uint32_t layer, uint32_t faceSlice, size_t* pOffset) const;

    /** @brief Return the KHR Data Format color model, or KHR_DF_MODEL_UNSPECIFIED if empty. @note AI-generated documentation. */
    ColorModel getColorModel() const;

    /** @brief Return the KHR Data Format transfer function, or KHR_DF_TRANSFER_UNSPECIFIED if empty. @note AI-generated documentation. */
    TransferFunction getTransferFunction() const;

    /** @brief Return the KHR Data Format color primaries, or Primaries::UNSPECIFIED if empty. @note AI-generated documentation. */
    Primaries getPrimaries() const;

    /**
     * @brief Set the KHR Data Format transfer function (OETF) in the texture's DFD.
     * @param transferFunction Transfer function value (e.g. TransferFunction::LINEAR or TransferFunction::SRGB).
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode setTransferFunction(TransferFunction transferFunction);

    /**
     * @brief Set the KHR Data Format color primaries in the texture's DFD.
     * @param primaries Color primaries value (e.g. Primaries::BT709 or Primaries::DISPLAY_P3).
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode setPrimaries(Primaries primaries);

    /** @brief Return true if the texture uses premultiplied alpha. @note AI-generated documentation. */
    bool getPremultipliedAlpha() const;

    /** @brief Return number of color components in the texture format, or 0 if empty. @note AI-generated documentation. */
    uint32_t getNumComponents() const;

    /** @brief Query component count and per-component byte length. @note AI-generated documentation. */
    KtxErrorCode getComponentInfo(uint32_t* numComponents, uint32_t* componentByteLength) const;

    /** @brief Return pointer to the raw KHR Data Format Descriptor (DFD), or nullptr if empty. @note AI-generated documentation. */
    uint32_t* getDfd() const;

    /** @brief Return size of the DFD in bytes, or 0 if empty or absent. @note AI-generated documentation. */
    uint32_t getDfdSize() const;

    /** @brief Query the texture's X, Y, and Z orientation values. @note AI-generated documentation. */
    KtxErrorCode getOrientation(ktxOrientationX* x, ktxOrientationY* y, ktxOrientationZ* z) const;

    // -----------------------------------------------------------------------
    // Key-Value Metadata
    // -----------------------------------------------------------------------

    /** @brief Add or replace a binary key-value metadata entry. @note AI-generated documentation. */
    KtxErrorCode addKVPair(const char* key, uint32_t valueLen, const void* value);

    /** @brief Add or replace a NUL-terminated UTF-8 string metadata entry. @note AI-generated documentation. */
    KtxErrorCode addKVPairString(const char* key, const char* value);

    /** @brief Delete a key-value metadata entry by key. @note AI-generated documentation. */
    KtxErrorCode deleteKVPair(const char* key);

    /** @brief Look up a key-value metadata entry by key. @note AI-generated documentation. */
    KtxErrorCode findValue(const char* key, uint32_t* pValueLen, void** pValue) const;

    /** @brief Return the number of key-value metadata entries, or 0 if empty. @note AI-generated documentation. */
    uint32_t getKVPairCount() const;

    /** @brief Retrieve the key-value metadata entry at @p index. @note AI-generated documentation. */
    KtxErrorCode getKVPair(
        uint32_t index,
        const char** key,
        uint32_t* keyLen,
        const void** value,
        uint32_t* valueLen) const;

    /** @brief Return pointer to the raw serialized KV data buffer, or nullptr if empty. @note AI-generated documentation. */
    uint8_t* getKVData() const;

    /** @brief Return length of the raw serialized KV data buffer in bytes, or 0 if empty. @note AI-generated documentation. */
    uint32_t getKVDataLen() const;

    // -----------------------------------------------------------------------
    // OpenGL Upload
    // -----------------------------------------------------------------------

    /**
     * @brief Create an OpenGL / OpenGL ES texture object and upload all images.
     * @param pTexture Receives the GL texture name (or uploads into an existing non-zero name).
     * @param pTarget Receives the GL texture target.
     * @param pGlerror Optional pointer receiving any GL error code when KtxErrorCode::GL_ERROR is returned.
     * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
     * @note AI-generated documentation.
     */
    KtxErrorCode glUpload(GLuint* pTexture, GLenum* pTarget, GLenum* pGlerror);

private:
    explicit Ktx2Texture(ktxTexture2* texture) noexcept;
    void reset(ktxTexture2* texture) noexcept;

    // Upload functions in the optional WGPU.hpp / Vulkan.hpp headers need the native pointer.
    // Elaborated types keep this header free of WebGPU and libktx Vulkan headers.
    friend API_EXPORT KtxErrorCode wgpuUpload(Ktx2Texture& texture, ::WGPUDeviceImpl* device, ::WGPUQueueImpl* queue, uint64_t usage, ::WGPUTextureImpl** pTexture);
    friend API_EXPORT KtxErrorCode vkUpload(Ktx2Texture& texture, ::ktxVulkanDeviceInfo* vdi, ::ktxVulkanTexture* vkTexture);
    friend API_EXPORT KtxErrorCode vkUploadEx(Ktx2Texture& texture, ::ktxVulkanDeviceInfo* vdi, ::ktxVulkanTexture* vkTexture, VkImageTiling tiling, VkImageUsageFlags usageFlags, VkImageLayout finalLayout);

    ktxTexture2* m_texture = nullptr;
    KtxErrorCode m_lastError = KtxErrorCode::SUCCESS;
};

/**
 * @brief Query block dimensions and byte size for a VkFormat.
 * @param vkFormat Vulkan format to query.
 * @param outInfo Receives the block width, height, depth, and bytes per block.
 * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE for VK_FORMAT_UNDEFINED, or another KtxErrorCode.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode getFormatInfo(VkFormat vkFormat, ris_ktxFormatInfo& outInfo);

/**
 * @brief Load OpenGL function pointers required by Ktx2Texture::glUpload().
 * @param pfnGLGetProcAddress Loader function (e.g. SDL_GL_GetProcAddress), or nullptr for default loader.
 * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode loadOpenGL(PFNGLGETPROCADDRESS pfnGLGetProcAddress);

/**
 * @brief Return a static human-readable string describing a KtxErrorCode.
 * @param error The error code.
 * @return Statically allocated NUL-terminated string.
 * @note AI-generated documentation.
 */
API_EXPORT const char* errorString(KtxErrorCode error);

} // namespace ris_ktx2

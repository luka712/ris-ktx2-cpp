#pragma once

/**
 * @file ris_ktx.hpp
 * @brief Public C API of ris_ktx2: create, load, write, compress, transcode, query and upload KTX2 textures. Thin wrapper over libktx, callable from C# via P/Invoke.
 *
 * @note AI-generated documentation.
 */

#include "ktx.h"
#include <stdio.h>
#include <stdlib.h>
#include "macros.hpp"
#include <stdint.h>
#include <stddef.h>
#include <vulkan/vulkan.h>
#include "ris_ktxTextureCreateInfo.hpp"
#include "ris_ktxBasisParams.hpp"
#include "ris_ktxAstcParams.hpp"
#include "ris_ktxFormatInfo.hpp"

#ifdef __cplusplus
extern "C" {
#endif
// ---------------------------------------------------------------------------
// Creation & Destruction
// ---------------------------------------------------------------------------

/**
 * @brief Create a new KTX2 texture.
 * @param createInfo      Texture creation parameters.
 * @param storageAllocation Storage allocation mode.
 * @param newTex          Receives the created texture pointer.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_Create(
    const ris_ktxTextureCreateInfo *createInfo,
    uint32_t storageAllocation,
    ktxTexture2 **newTex);

/**
 * @brief Load a KTX2 texture from a file.
 * @param filename   Path to the .ktx2 file.
 * @param createFlags Creation flags (e.g. KTX_TEXTURE_CREATE_NO_FLAGS).
 * @param newTex     Receives the created texture pointer.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromNamedFile(
    const char *filename,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex);

/**
 * @brief Load a KTX2 texture from KTX2 file bytes already in memory.
 *
 * Wraps ktxTexture2_CreateFromMemory(). The bytes are only read during the call; the caller keeps
 * ownership of the buffer and may free it afterwards.
 *
 * @param bytes      Pointer to the KTX2 file bytes.
 * @param size       Number of bytes in @p bytes.
 * @param createFlags Creation flags (e.g. KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT).
 * @param newTex     Receives the created texture pointer. Destroy it with ris_ktxTexture2_Destroy().
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p bytes or @p newTex is null or @p size is 0,
 *         or another KTX_error_code if the data is not valid KTX2.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromMemory(
    const uint8_t *bytes,
    size_t size,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex);

/**
 * @brief Load a KTX2 texture from an open stdio stream.
 *
 * Wraps ktxTexture2_CreateFromStdioStream(). The stream is read from its current position and is
 * not closed; the caller keeps ownership of @p stdioStream and must keep it open while the texture
 * is alive if it was created without KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT (deferred loading).
 *
 * @param stdioStream Open stdio stream positioned at the start of the KTX2 data.
 * @param createFlags Creation flags (e.g. KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT).
 * @param newTex      Receives the created texture pointer. Destroy it with ris_ktxTexture2_Destroy().
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p stdioStream or @p newTex is null,
 *         or another KTX_error_code if the data is not valid KTX2.
 * @note AI-generated documentation.
 */
#if defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
static inline KTX_error_code ris_ktxTexture2_CreateFromStdioStream(
    FILE *stdioStream,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex);
#else
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromStdioStream(
    FILE *stdioStream,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex);
#endif

/**
 * @brief Load a KTX2 texture from a libktx ktxStream.
 *
 * Wraps ktxTexture2_CreateFromStream(). The stream is copied into the texture, so @p stream itself
 * may be freed after the call, but the resource it refers to (e.g. the buffer of a custom stream)
 * must stay valid while the texture is alive if it was created without
 * KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT (deferred loading). The stream's destruct callback is
 * invoked when the texture is destroyed if the stream's data pointer is non-null.
 *
 * @param stream      Initialized ktxStream positioned at the start of the KTX2 data.
 * @param createFlags Creation flags (e.g. KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT).
 * @param newTex      Receives the created texture pointer. Destroy it with ris_ktxTexture2_Destroy().
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p stream or @p newTex is null,
 *         or another KTX_error_code if the data is not valid KTX2.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromStream(
    ktxStream *stream,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex);

/**
 * @brief Destroy a KTX2 texture.
 * @param This Texture to destroy.
 */
API_EXPORT
void ris_ktxTexture2_Destroy(const ktxTexture2 *This);

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------

/**
 * @brief Write a KTX2 texture to a file.
 * @param This    Texture to write.
 * @param dstname Destination file path.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToNamedFile(
    const ktxTexture2 *This,
    const char *const dstname);

/**
 * @brief Serialize a KTX2 texture to a newly allocated memory block, as a complete KTX2 file.
 *
 * Wraps ktxTexture2_WriteToMemory(). The returned block is owned by the caller and must be
 * released with ris_ktxTexture2_FreeMemory().
 *
 * @param This   Texture to write.
 * @param bytes  Receives a pointer to the allocated KTX2 file bytes.
 * @param size   Receives the number of bytes written to @p bytes.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if any pointer is null, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToMemory(
    const ktxTexture2 *This,
    uint8_t **bytes,
    size_t *size);

/**
 * @brief Write a KTX2 texture to an open stdio stream.
 *
 * Wraps ktxTexture2_WriteToStdioStream(). Data is written at the stream's current position and the
 * stream is not closed; the caller keeps ownership of @p dstsstr.
 *
 * @param This    Texture to write.
 * @param dstsstr Destination stdio stream opened for writing (or updating).
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This or @p dstsstr is null,
 *         or another KTX_error_code.
 * @note AI-generated documentation.
 */
#if defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
static inline KTX_error_code ris_ktxTexture2_WriteToStdioStream(
    ktxTexture2 *This,
    FILE *dstsstr);
#else
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToStdioStream(
    ktxTexture2 *This,
    FILE *dstsstr);
#endif

/**
 * @brief Write a KTX2 texture to a libktx ktxStream.
 *
 * Wraps ktxTexture2_WriteToStream(). Data is written at the stream's current position. The stream
 * is not destructed; the caller keeps ownership of @p dststr.
 *
 * @param This   Texture to write.
 * @param dststr Destination ktxStream.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This or @p dststr is null,
 *         or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToStream(
    ktxTexture2 *This,
    ktxStream *dststr);

/**
 * @brief Free a memory block returned by ris_ktxTexture2_WriteToMemory().
 *
 * The block must be freed by this library because it was allocated by it (the C# side cannot
 * free it with its own allocator).
 *
 * @param bytes Pointer returned in bytes by ris_ktxTexture2_WriteToMemory(). Null is ignored.
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_ktxTexture2_FreeMemory(uint8_t *bytes);

// ---------------------------------------------------------------------------
// Image Data Manipulation
// ---------------------------------------------------------------------------

/**
 * @brief Set image data from memory for a specific mip/array/face.
 * @param This     Target texture.
 * @param level    Mipmap level.
 * @param layer    Array layer.
 * @param faceSlice Face or slice index.
 * @param src      Source data pointer.
 * @param srcSize  Size of source data in bytes.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_SetImageFromMemory(
    ktxTexture2 *This,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    const uint8_t *src,
    size_t srcSize);

/**
 * @brief Set image data from an open stdio stream for a specific mip/array/face.
 *
 * Wraps ktxTexture_SetImageFromStdioStream(). Reads @p srcSize bytes from the current position of
 * @p src. The stream is not closed; the caller keeps ownership of it.
 *
 * @param This      Target texture.
 * @param level     Mipmap level.
 * @param layer     Array layer.
 * @param faceSlice Face or slice index.
 * @param src       Source stdio stream positioned at the image data.
 * @param srcSize   Number of bytes to read from @p src.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This or @p src is null,
 *         or another KTX_error_code.
 * @note AI-generated documentation.
 */
#if defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
static inline KTX_error_code ris_ktxTexture2_SetImageFromStdioStream(
    ktxTexture2 *This,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    FILE *src,
    size_t srcSize);
#else
API_EXPORT
KTX_error_code ris_ktxTexture2_SetImageFromStdioStream(
    ktxTexture2 *This,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    FILE *src,
    size_t srcSize);
#endif

/**
 * @brief Compress a KTX2 texture with Basis Universal ETC1S using default settings.
 *
 * Wraps ktxTexture2_CompressBasis(). The images are replaced in place and the texture then needs
 * transcoding (see ris_ktxTexture2_TranscodeBasis()). Use ris_ktxTexture2_CompressBasisEx() for UASTC or
 * other settings.
 *
 * @param This    Texture with uncompressed images to compress.
 * @param quality ETC1S quality level, range [1,255]. 0 selects the libktx default (128).
 * @return KTX_SUCCESS on success, or a KTX_error_code (e.g. KTX_INVALID_OPERATION if the texture is
 *         already compressed or supercompressed).
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressBasis(ktxTexture2 *This, uint32_t quality);

/**
 * @brief Compress a KTX2 texture using Basis Universal.
 * @param This   Texture to compress.
 * @param params Compression parameters.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressBasisEx(
    ktxTexture2 *This,
    const ris_ktxBasisParams *params);

/**
    * @brief Encode and compress a ktx texture with uncompressed images to astc.
    * The images are either encoded to ASTC block-compressed format.
    * The encoded images replace the original images and the texture's fields including the DFD are modified to reflect the new state.
    * Such textures can be directly uploaded to a GPU via a graphics API.
 * @param This pointer to the ktxTexture2 object of interest.
 * @param quality Compression quality, a value from 0 - 100. Higher=higher quality/slower speed. Lower=lower quality/faster speed. Negative values for quality are considered > 100.
 * @return KTX_SUCCESS on success, other KTX_* enum values on error.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressAstc(ktxTexture2 *This, uint32_t quality);

/**
 * @brief Encode a KTX2 texture with uncompressed images to ASTC, using extended parameters.
 *
 * Wraps ktxTexture2_CompressAstcEx(). The images are replaced in place and the texture's vkFormat
 * becomes the matching ASTC format (e.g. VK_FORMAT_ASTC_6x6_SRGB_BLOCK).
 *
 * @param This   Texture with uncompressed images to compress.
 * @param params Encoder settings. Start from ris_ktxAstcParams_InitDefaults().
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressAstcEx(ktxTexture2 *This, ris_ktxAstcParams *params);

/**
 * @brief Transcode a Basis Universal compressed KTX2 texture.
 * @param This           The KTX2 texture (must need transcoding).
 * @param fmt           Desired transcode target format (e.g. KTX_TTF_BC7_RGBA).
 * @param transcodeFlags Transcoding flags (e.g. 0 for default).
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_TranscodeBasis(
    ktxTexture2 *This,
    ktx_transcode_fmt_e fmt,
    ktx_transcode_flags transcodeFlags);

/**
 * @brief Decode ASTC block-compressed image data back to uncompressed RGBA8.
 *
 * Wraps ktxTexture2_DecodeAstc(). On success the images are replaced in place and the texture's
 * vkFormat becomes VK_FORMAT_R8G8B8A8_UNORM or VK_FORMAT_R8G8B8A8_SRGB, matching the transfer function.
 *
 * @param This Texture holding ASTC data.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This is null, KTX_INVALID_OPERATION if the
 *         texture is not ASTC, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DecodeAstc(ktxTexture2 *This);

/**
 * @brief Convert an uncompressed RGBA8 KTX2 texture into a compact 16-bit packed format.
 *
 * Allocates a new KTX2 texture with the same dimensions, mip levels, array layers, faces,
 * orientation, and key-value metadata as @p This, packing each RGBA8 pixel into one
 * little-endian 16-bit word. @p This is not modified or destroyed.
 *
 * Supported target formats:
 * - VK_FORMAT_R4G4B4A4_UNORM_PACK16 (high 4 bits of R, G, B, A)
 * - VK_FORMAT_R5G6B5_UNORM_PACK16 (high 5 bits of R and B, 6 bits of G; alpha dropped)
 * - VK_FORMAT_R5G5B5A1_UNORM_PACK16 (high 5 bits of R, G, B; 1-bit alpha set when A >= 128)
 *
 * @param This     Source texture holding uncompressed VK_FORMAT_R8G8B8A8_UNORM or VK_FORMAT_R8G8B8A8_SRGB data.
 * @param vkFormat Target compact Vulkan format.
 * @param newTex   Receives the newly created compact texture on success (caller must destroy with ris_ktxTexture2_Destroy()).
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This or @p newTex is null or @p vkFormat is unsupported,
 *         KTX_INVALID_OPERATION if @p This needs transcoding, is supercompressed, or is not RGBA8,
 *         or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_ConvertCompact(
    ktxTexture2 *This,
    VkFormat vkFormat,
    ktxTexture2 **newTex);

// ---------------------------------------------------------------------------
// Compression
// ---------------------------------------------------------------------------

/**
 * Deflate the data in a ktxTexture2 object using miniz (ZLIB).
 * The texture's levelIndex, dataSize, DFD, data pointer, and supercompressionScheme
 * will all be updated after successful deflation to reflect the deflated data.
 * @param This Pointer to the ktxTexture2 object of interest.
 * @param level Set speed vs compression ratio trade-off. Values between 1 and 9 are accepted. The lower the level the faster.
 * @return The ktx error code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DeflateZLIB(ktxTexture2 *This,
                                           const ktx_uint32_t level);

/**
 * Deflate the data in a ktxTexture2 object using Zstandard.
 * The texture's levelIndex, dataSize, DFD, data pointer, and supercompressionScheme will
 * all be updated after successful deflation to reflect the deflated data.
 * @param This Pointer to the ktxTexture2 object of interest.
 * @param level Set speed vs compression ratio trade-off. Values between 1 and 22 are accepted. The lower the level the faster. Values above 20 should be used with caution as they require more memory.
 * @return The ktx error code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DeflateZstd(
    ktxTexture2 *This,
    const ktx_uint32_t level);

// ---------------------------------------------------------------------------
// Query Helpers
// ---------------------------------------------------------------------------

/**
 * @brief Get the width of the texture.
 * @param This Texture pointer.
 * @return Texture width in pixels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetWidth(const ktxTexture2 *This);

/**
 * @brief Get the height of the texture.
 * @param This Texture pointer.
 * @return Texture height in pixels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetHeight(const ktxTexture2 *This);

/**
 * @brief Get the depth of the texture's base level.
 *
 * Wraps libktx's baseDepth. For 2D textures this is 1 when the texture was created with
 * ris_ktxTexture2_Create(), and may be 0 on a texture loaded from a file whose KTX2 header
 * pixelDepth is 0.
 *
 * @param This Texture pointer.
 * @return Base depth in pixels, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetDepth(const ktxTexture2 *This);

/**
 * @brief Get the number of dimensions in the texture (1, 2 or 3).
 *
 * Wraps libktx's numDimensions.
 *
 * @param This Texture pointer.
 * @return Number of dimensions, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumDimensions(const ktxTexture2 *This);

/**
 * @brief Check whether the texture's format is a block-compressed format.
 *
 * Wraps libktx's isCompressed.
 *
 * @param This Texture pointer.
 * @return 1 if the format is block-compressed, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_IsCompressed(const ktxTexture2 *This);

/**
 * @brief Check whether mipmaps should be generated when the texture is uploaded to a 3D API.
 *
 * Wraps libktx's generateMipmaps, which is set from ris_ktxTextureCreateInfo.generateMipmaps
 * on create, or from the KTX2 file on load. Must be 0 when the texture has more than one mip level.
 *
 * @param This Texture pointer.
 * @return 1 if mipmaps should be generated on upload, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetGenerateMipmaps(const ktxTexture2 *This);

/**
 * @brief Get the total size of the image data, for all levels, layers and faces.
 * @param This Texture pointer.
 * @return Size of the image data in bytes, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
size_t ris_ktxTexture2_GetDataSize(const ktxTexture2 *This);

/**
 * @brief Get the uncompressed size of the texture's image data in bytes.
 *
 * Wraps ktxTexture_GetDataSizeUncompressed(). For supercompressed textures loaded without
 * KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, returns the size of the inflated image data.
 *
 * @param This Texture pointer.
 * @return Uncompressed image data size in bytes, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
size_t ris_ktxTexture2_GetDataSizeUncompressed(ktxTexture2 *This);

/**
 * @brief Load image data from the texture's underlying stream (deferred loading).
 *
 * Wraps ktxTexture2_LoadImageData(). Use after creating a texture without
 * KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT. Pass @p pBuffer = NULL and @p bufSize = 0 to load
 * into the texture's internal storage, or pass a caller-allocated buffer of at least
 * ris_ktxTexture2_GetDataSize() bytes.
 *
 * @param This    Texture pointer.
 * @param pBuffer Destination buffer, or NULL to allocate internal storage.
 * @param bufSize Size of @p pBuffer in bytes, or 0 when @p pBuffer is NULL.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_LoadImageData(
    ktxTexture2 *This,
    uint8_t *pBuffer,
    size_t bufSize);

/**
 * @brief Load deflated (supercompressed) image data from the texture's underlying stream without inflating.
 *
 * Wraps ktxTexture2_LoadDeflatedImageData(). Intended for specialized inspection or testing scenarios;
 * most callers should use ris_ktxTexture2_LoadImageData().
 *
 * @param This    Texture pointer.
 * @param pBuffer Destination buffer, or NULL to allocate internal storage.
 * @param bufSize Size of @p pBuffer in bytes, or 0 when @p pBuffer is NULL.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_LoadDeflatedImageData(
    ktxTexture2 *This,
    uint8_t *pBuffer,
    size_t bufSize);

/**
 * @brief Get the texture's pData pointer to the raw image data.
 *
 * Same data as ris_ktxTexture2_GetData(). The memory is owned by the texture: do not free it,
 * and do not use it after ris_ktxTexture2_Destroy().
 *
 * @param This Texture pointer.
 * @return Pointer to the image data, or null if @p This is null or no image data is loaded.
 * @note AI-generated documentation.
 */
API_EXPORT
unsigned char *ris_ktxTexture2_GetPData(const ktxTexture2 *This);

/**
 * @brief Get the number of mipmap levels.
 * @param This Texture pointer.
 * @return Number of mipmap levels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumLevels(const ktxTexture2 *This);

/**
 * @brief Get the number of array layers.
 *
 * This is libktx's numLayers, which is 1 for a texture that is not an array (unlike the raw
 * KTX2 header layerCount, which is 0 in that case). Use ris_ktxTexture2_IsArray() to tell them apart.
 *
 * @param This Texture pointer.
 * @return Number of array layers, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumLayers(const ktxTexture2 *This);

/**
 * @brief Check whether the texture is an array texture.
 * @param This Texture pointer.
 * @return 1 if the texture is an array texture, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_IsArray(const ktxTexture2 *This);

/**
 * @brief Get the number of faces.
 *
 * Wraps libktx's numFaces: 6 for a cube map, 1 otherwise.
 *
 * @param This Texture pointer.
 * @return Number of faces, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumFaces(const ktxTexture2 *This);

/**
 * @brief Check whether the texture is a cube map.
 *
 * Wraps libktx's isCubemap, which is set when the texture was created or loaded with 6 faces.
 *
 * @param This Texture pointer.
 * @return 1 if the texture is a cube map, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_IsCubemap(const ktxTexture2 *This);

/**
 * @brief Get the pitch of one row of an image at a mip level.
 *
 * Wraps ktxTexture_GetRowPitch(). For block-compressed formats a row is one row of blocks.
 *
 * @param This   Texture pointer.
 * @param level Mipmap level.
 * @return Row pitch in bytes, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetRowPitch(const ktxTexture2 *This, uint32_t level);

/**
 * @brief Get the size of one element of the texture's images.
 *
 * Wraps ktxTexture_GetElementSize(). An element is one texel for uncompressed formats and one
 * block for block-compressed formats.
 *
 * @param This Texture pointer.
 * @return Element size in bytes, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetElementSize(const ktxTexture2 *This);

/**
 * @brief Get the Vulkan format of the texture.
 * @param This Texture pointer.
 * @return VkFormat value.
 */
API_EXPORT VkFormat ris_ktxTexture2_GetVkFormat(const ktxTexture2 *This);

/**
 * @brief Get a pointer to the raw texture data.
 * @param This Texture pointer.
 * @return Pointer to texture data.
 */
API_EXPORT
uint8_t *ris_ktxTexture2_GetData(const ktxTexture2 *This);

/**
 * @brief Check if the texture needs transcoding.
 * @param This Texture pointer.
 * @return 1 if transcoding is needed, 0 otherwise.
 */
API_EXPORT
uint32_t ris_ktxTexture2_NeedsTranscoding(ktxTexture2 *This);

/**
 * @brief Get the size of an image at a specific mip level.
 * @param This   Texture pointer.
 * @param level Mipmap level.
 * @return Image size in bytes.
 */
API_EXPORT
size_t ris_ktxTexture2_GetImageSize(const ktxTexture2 *This, uint32_t level);

/**
 * @brief Get the size in bytes of all the images in a mip level.
 *
 * Wraps ktxTexture2_GetLevelSize(). For arrays this is the size of all layers in the level, for
 * cubemaps the size of all faces in the level, and for 3D textures the size of all depth slices
 * in the level. For supercompressed data it is the size after supercompression is undone.
 * Unlike ris-ktx2-ts, the value reflects the current data, so it updates after transcoding,
 * compression and deflate.
 *
 * @param This  Texture pointer.
 * @param level Mipmap level, 0 for the base level.
 * @return Level size in bytes, or 0 if @p This is null or @p level is out of range.
 * @note AI-generated documentation.
 */
API_EXPORT
size_t ris_ktxTexture2_GetLevelSize(const ktxTexture2 *This, uint32_t level);

/**
 * @brief Get the supercompression scheme used.
 * @param This Texture pointer.
 * @return ktxSupercmpScheme value.
 */
API_EXPORT
ktxSupercmpScheme ris_ktxTexture2_GetSupercompressionScheme(ktxTexture2 *This);

/**
 * @brief Get the offset of an image in the data block.
 * @param This      Texture pointer.
 * @param level    Mipmap level.
 * @param layer    Array layer.
 * @param faceSlice Face or slice index.
 * @param pOffset  Receives the offset in bytes.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GetImageOffset(
    const ktxTexture2 *This,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    size_t *pOffset);


/**
 * Retrieve the DFD color model of the images.
 * @param This - pointer to the ktxTexture2 object of interest.
 * @return A khr_df_transfer enum value specifying the color model.
 */
API_EXPORT
khr_df_model_e ris_ktxTexture2_GetColorModel_e(ktxTexture2 *This);

/**
 * @brief Retrieve the transfer function (OETF) of the images from the DFD.
 *
 * Wraps ktxTexture2_GetTransferFunction_e() (libktx 4.4 name of ktxTexture2_GetOETF_e()).
 * KHR_DF_TRANSFER_SRGB means sRGB-encoded color, KHR_DF_TRANSFER_LINEAR means linear.
 *
 * @param This Texture pointer.
 * @return A khr_df_transfer_e value, or KHR_DF_TRANSFER_UNSPECIFIED if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
khr_df_transfer_e ris_ktxTexture2_GetTransferFunction_e(ktxTexture2 *This);

/**
 * @brief Retrieve the color primaries of the images from the DFD.
 *
 * Wraps ktxTexture2_GetPrimaries_e().
 *
 * @param This Texture pointer.
 * @return A khr_df_primaries_e value, or KHR_DF_PRIMARIES_UNSPECIFIED if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
khr_df_primaries_e ris_ktxTexture2_GetPrimaries_e(ktxTexture2 *This);

/**
 * @brief Set the transfer function (OETF) of the images in the DFD.
 *
 * Wraps ktxTexture2_SetTransferFunction().
 *
 * @param This Texture pointer.
 * @param tf   Transfer function value (e.g. KHR_DF_TRANSFER_LINEAR or KHR_DF_TRANSFER_SRGB).
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_SetTransferFunction(
    ktxTexture2 *This,
    khr_df_transfer_e tf);

/**
 * @brief Set the OETF (transfer function) of the images in the DFD.
 *
 * Wraps ktxTexture2_SetOETF() (backward-compatibility alias for ktxTexture2_SetTransferFunction()).
 *
 * @param This Texture pointer.
 * @param oetf Transfer function value (e.g. KHR_DF_TRANSFER_LINEAR or KHR_DF_TRANSFER_SRGB).
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_SetOETF(
    ktxTexture2 *This,
    khr_df_transfer_e oetf);

/**
 * @brief Set the color primaries of the images in the DFD.
 *
 * Wraps ktxTexture2_SetPrimaries().
 *
 * @param This      Texture pointer.
 * @param primaries Color primaries value (e.g. KHR_DF_PRIMARIES_BT709 or KHR_DF_PRIMARIES_DISPLAYP3).
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_SetPrimaries(
    ktxTexture2 *This,
    khr_df_primaries_e primaries);

/**
 * @brief Check whether the DFD marks the image data as premultiplied alpha.
 *
 * Wraps ktxTexture2_GetPremultipliedAlpha().
 *
 * @param This Texture pointer.
 * @return 1 if the alpha is premultiplied, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetPremultipliedAlpha(ktxTexture2 *This);

/**
 * @brief Get the number of color components in the texture's format.
 *
 * Wraps ktxTexture2_GetNumComponents().
 *
 * @param This Texture pointer.
 * @return Number of components, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumComponents(ktxTexture2 *This);

/**
 * @brief Get the number of color components and the byte length of one component.
 *
 * Wraps ktxTexture2_GetComponentInfo().
 *
 * @param This                  Texture pointer.
 * @param numComponents        Receives the number of components. May be null.
 * @param componentByteLength  Receives the size of one component in bytes. May be null.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GetComponentInfo(
    ktxTexture2 *This,
    uint32_t *numComponents,
    uint32_t *componentByteLength);

/**
 * @brief Get a pointer to the texture's Khronos Data Format descriptor.
 *
 * The memory is owned by the texture: do not free it, and do not use it after
 * ris_ktxTexture2_Destroy(). The first uint32_t is the total size of the DFD in bytes,
 * including that size word, and is the same value as ris_ktxTexture2_GetDfdSize().
 *
 * @param This Texture pointer.
 * @return Pointer to the DFD, or null if @p This is null or has no DFD.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t *ris_ktxTexture2_GetDfd(const ktxTexture2 *This);

/**
 * @brief Get the size in bytes of the texture's Khronos Data Format descriptor.
 *
 * @param This Texture pointer.
 * @return Size of the DFD in bytes, or 0 if @p This is null or has no DFD.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetDfdSize(const ktxTexture2 *This);

/**
 * @brief Get the logical orientation of the images in each dimension.
 *
 * Wraps libktx's orientation, which is filled from the KTXorientation key-value pair when a
 * texture is loaded. A newly created texture has no orientation metadata, so the values are 0
 * until the texture is written and loaded, or until KTXorientation is added and the texture is
 * reloaded.
 *
 * @param This Texture pointer.
 * @param x   Receives the X orientation (KTX_ORIENT_X_LEFT or KTX_ORIENT_X_RIGHT). May be null.
 * @param y   Receives the Y orientation (KTX_ORIENT_Y_UP or KTX_ORIENT_Y_DOWN). May be null.
 * @param z   Receives the Z orientation (KTX_ORIENT_Z_IN or KTX_ORIENT_Z_OUT). May be null.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GetOrientation(
    const ktxTexture2 *This,
    ktxOrientationX *x,
    ktxOrientationY *y,
    ktxOrientationZ *z);

/**
 * @brief Get the block layout of a Vulkan format.
 *
 * The layout is read from the data format descriptor libktx generates for @p vkFormat, so every
 * format libktx can create a texture with is supported.
 *
 * @param vkFormat Format to describe.
 * @param outInfo  Receives the block layout.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p outInfo is null or @p vkFormat is
 *         VK_FORMAT_UNDEFINED, or the libktx error if libktx does not support @p vkFormat.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxGetFormatInfo(VkFormat vkFormat, ris_ktxFormatInfo *outInfo);

// ---------------------------------------------------------------------------
// Key-Value Metadata
// ---------------------------------------------------------------------------

/**
 * @brief Add a key-value pair to the texture's KTX2 metadata.
 *
 * Wraps ktxHashList_AddKVPair() on the texture's kvDataHead. KTX2 requires unique keys: call
 * ris_ktxTexture2_DeleteKVPair() first if @p key may already be present. The pair is included in
 * the next ris_ktxTexture2_WriteToMemory() or ris_ktxTexture2_WriteToNamedFile().
 *
 * @param This      Texture pointer.
 * @param key      UTF-8, NUL-terminated metadata key.
 * @param valueLen Number of bytes in @p value.
 * @param value    Value bytes. May be null if @p valueLen is 0.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This or @p key is null or @p key is empty.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_AddKVPair(
    ktxTexture2 *This,
    const char *key,
    uint32_t valueLen,
    const void *value);

/**
 * @brief Add a string key-value pair to the texture's KTX2 metadata.
 *
 * Convenience wrapper around ris_ktxTexture2_AddKVPair(). The stored value includes the trailing
 * NUL, as required for KTX2 string metadata (for example KTXwriter, KTXorientation, KTXswizzle).
 *
 * @param This   Texture pointer.
 * @param key   UTF-8, NUL-terminated metadata key.
 * @param value UTF-8, NUL-terminated string value.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This, @p key or @p value is null or
 *         @p key is empty.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_AddKVPairString(
    ktxTexture2 *This,
    const char *key,
    const char *value);

/**
 * @brief Delete a key-value pair from the texture's KTX2 metadata.
 *
 * Wraps ktxHashList_DeleteKVPair(). Has no effect when @p key is not present.
 *
 * @param This Texture pointer.
 * @param key UTF-8, NUL-terminated metadata key to remove.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This or @p key is null.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DeleteKVPair(ktxTexture2 *This, const char *key);

/**
 * @brief Look up a key in the texture's KTX2 metadata and return the value.
 *
 * Wraps ktxHashList_FindValue(). The returned pointer is owned by the texture: do not free it,
 * and do not use it after ris_ktxTexture2_DeleteKVPair() for the same key or after
 * ris_ktxTexture2_Destroy().
 *
 * @param This      Texture pointer.
 * @param key      UTF-8, NUL-terminated metadata key to find.
 * @param pValueLen Receives the number of bytes in the value.
 * @param pValue    Receives a pointer to the value bytes.
 * @return KTX_SUCCESS on success, KTX_NOT_FOUND if @p key is not present, or KTX_INVALID_VALUE
 *         if @p This, @p key, @p pValueLen or @p pValue is null.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_FindValue(
    ktxTexture2 *This,
    const char *key,
    uint32_t *pValueLen,
    void **pValue);

/**
 * @brief Get the number of key-value pairs in the texture's KTX2 metadata.
 *
 * @param This Texture pointer.
 * @return Number of pairs, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetKVPairCount(const ktxTexture2 *This);

/**
 * @brief Get the key and value of a metadata pair by index.
 *
 * Indices run from 0 to ris_ktxTexture2_GetKVPairCount() - 1. The order is the order of the
 * libktx hash list, not necessarily sorted. The returned pointers are owned by the texture:
 * do not free them, and do not use them after ris_ktxTexture2_DeleteKVPair() or
 * ris_ktxTexture2_Destroy().
 *
 * @param This      Texture pointer.
 * @param index    Zero-based index of the pair.
 * @param key      Receives a pointer to the UTF-8, NUL-terminated key. May be null.
 * @param keyLen   Receives the key length in bytes, including the trailing NUL. May be null.
 * @param value    Receives a pointer to the value bytes. May be null.
 * @param valueLen Receives the number of bytes in the value. May be null.
 * @return KTX_SUCCESS on success, or KTX_INVALID_VALUE if @p This is null or @p index is out of range.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GetKVPair(
    const ktxTexture2 *This,
    uint32_t index,
    const char **key,
    uint32_t *keyLen,
    const void **value,
    uint32_t *valueLen);

/**
 * @brief Get a pointer to the raw key-value data block of a loaded texture.
 *
 * This is libktx's kvData field. It is set only when the texture was loaded with
 * KTX_TEXTURE_CREATE_RAW_KVDATA_BIT; otherwise it is null and the metadata is in the hash list
 * (see ris_ktxTexture2_FindValue() and ris_ktxTexture2_GetKVPair()). The memory is owned by the
 * texture: do not free it, and do not use it after ris_ktxTexture2_Destroy().
 *
 * @param This Texture pointer.
 * @return Pointer to the raw key-value block, or null if @p This is null or no raw block is present.
 * @note AI-generated documentation.
 */
API_EXPORT
uint8_t *ris_ktxTexture2_GetKVData(const ktxTexture2 *This);

/**
 * @brief Get the length of the raw key-value data block of a loaded texture.
 *
 * This is libktx's kvDataLen field. It is 0 unless the texture was loaded with
 * KTX_TEXTURE_CREATE_RAW_KVDATA_BIT.
 *
 * @param This Texture pointer.
 * @return Length of the raw key-value block in bytes, or 0 if @p This is null or no raw block is present.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetKVDataLen(const ktxTexture2 *This);

// ---------------------------------------------------------------------------
// OpenGL Upload
// ---------------------------------------------------------------------------

/**
 * @brief Load the OpenGL function pointers needed by ris_ktxTexture2_GLUpload().
 *
 * Wraps ktxLoadOpenGL(). Call it once with a current OpenGL {,ES} context before the first upload,
 * passing the context's proc-address function (e.g. SDL_GL_GetProcAddress or glfwGetProcAddress).
 *
 * @param pfnGLGetProcAddress Function that returns the address of an OpenGL function by name.
 * @return KTX_SUCCESS on success, or a KTX_error_code if the functions could not be loaded.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxLoadOpenGL(PFNGLGETPROCADDRESS pfnGLGetProcAddress);

/**
 * @brief Create an OpenGL {,ES} texture object from the texture and upload all of its images.
 *
 * Wraps ktxTexture_GLUpload() with the same parameter layout as that API. Requires a current OpenGL
 * context. Does not transcode: call ris_ktxTexture2_TranscodeBasis() first if
 * ris_ktxTexture2_NeedsTranscoding() returns 1. libktx default filters are used; a texture with one
 * level needs GL_TEXTURE_MIN_FILTER set to GL_LINEAR (or mipmaps) before it can be sampled.
 *
 * @param This      Texture to upload.
 * @param pTexture  Receives the GL texture name. If it points to a non-zero name, that texture is used instead of a new one.
 * @param pTarget   Receives the GL target, e.g. GL_TEXTURE_2D or GL_TEXTURE_2D_ARRAY.
 * @param pGlerror  Receives the GL error when the result is KTX_GL_ERROR. May be null.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p This, @p pTexture or @p pTarget is null,
 *         KTX_GL_ERROR on an OpenGL error, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GLUpload(
    ktxTexture2 *This,
    GLuint *pTexture,
    GLenum *pTarget,
    GLenum *pGlerror);

// ---------------------------------------------------------------------------
// Errors
// ---------------------------------------------------------------------------

/**
 * @brief Get a human-readable string for a KTX error code.
 *
 * Wraps ktxErrorString(). The returned string is static: do not free it.
 *
 * @param error The error code.
 * @return A null-terminated, statically allocated string.
 * @note AI-generated documentation.
 */
API_EXPORT
const char *ris_ktxErrorString(KTX_error_code error);

/**
 * Creates a KTX2 texture copy.
 * @param orig The original texture.
 * @param newTex The new texture.
 * @return The KTX error code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateCopy(ktxTexture2 *orig, ktxTexture2 **newTex);

// ---------------------------------------------------------------------------
// Video
// ---------------------------------------------------------------------------

/**
 * @brief Check whether the texture is a video texture.
 *
 * Wraps libktx's ktxTexture2::isVideo, which is set from the KTX2 file on load.
 *
 * @param This Texture pointer.
 * @return 1 if the texture is a video texture, 0 otherwise or if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_IsVideo(const ktxTexture2 *This);

/**
 * @brief Get the duration of the video texture.
 *
 * Wraps libktx's ktxTexture2::duration.
 *
 * @param This Texture pointer.
 * @return Video duration in timescale units, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetDuration(const ktxTexture2 *This);

/**
 * @brief Get the timescale of the video texture.
 *
 * Wraps libktx's ktxTexture2::timescale.
 *
 * @param This Texture pointer.
 * @return Timescale (units per second), or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetTimescale(const ktxTexture2 *This);

/**
 * @brief Get the loop count of the video texture.
 *
 * Wraps libktx's ktxTexture2::loopcount.
 *
 * @param This Texture pointer.
 * @return Loop count, or 0 if @p This is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetLoopcount(const ktxTexture2 *This);

// ---------------------------------------------------------------------------
// Iteration
// ---------------------------------------------------------------------------

/**
 * @brief Iterate over the mip levels of a KTX2 texture.
 *
 * Wraps ktxTexture2_IterateLevels(). Calls @p iterCb once per mip level, from the smallest
 * level to the base level. For non-array cubemaps the block passed to the callback contains
 * all faces of the level. Only supported when the supercompression scheme is KTX_SS_NONE.
 *
 * @param texture  Texture pointer.
 * @param iterCb   Callback receiving each level.
 * @param userdata Pointer passed through to @p iterCb.
 * @return KTX_SUCCESS on success, the callback's error if it stops early, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_IterateLevels(
    ktxTexture2 *texture,
    PFNKTXITERCB iterCb,
    void *userdata);

/**
 * @brief Iterate over the levels and faces of a KTX2 texture.
 *
 * Wraps ktxTexture_IterateLevelFaces(). Calls @p iterCb once per mip level, except for
 * non-array cubemaps where it is called once per face of each level. The blocks reflect how
 * OpenGL needs the images.
 *
 * @param texture  Texture pointer.
 * @param iterCb   Callback receiving each level or face.
 * @param userdata Pointer passed through to @p iterCb.
 * @return KTX_SUCCESS on success, the callback's error if it stops early, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_IterateLevelFaces(
    ktxTexture2 *texture,
    PFNKTXITERCB iterCb,
    void *userdata);

/**
 * @brief Iterate over the levels and faces of a KTX2 texture while loading the image data.
 *
 * Wraps ktxTexture2_IterateLoadLevelFaces(). Like ris_ktxTexture2_IterateLevelFaces(), but loads
 * each level from the texture's source stream into a temporary buffer, inflating Zstd or ZLIB
 * supercompression first. The buffer is reused for each level and freed when the function
 * returns, so the callback must copy the data it wants to keep. Only valid for textures created
 * from a file, memory or stream without KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT.
 *
 * @param texture  Texture pointer.
 * @param iterCb   Callback receiving each level or face.
 * @param userdata Pointer passed through to @p iterCb.
 * @return KTX_SUCCESS on success, the callback's error if it stops early, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_IterateLoadLevelFaces(
    ktxTexture2 *texture,
    PFNKTXITERCB iterCb,
    void *userdata);

// ---------------------------------------------------------------------------
// Strings
// ---------------------------------------------------------------------------

/**
 * @brief Get a human-readable string for a supercompression scheme.
 *
 * Wraps ktxSupercompressionSchemeString(). The returned string is static: do not free it.
 *
 * @param scheme The supercompression scheme.
 * @return A null-terminated, statically allocated string.
 * @note AI-generated documentation.
 */
API_EXPORT
const char *ris_ktxSupercompressionSchemeString(ktxSupercmpScheme scheme);

/**
 * @brief Get a human-readable string for a Basis transcode target format.
 *
 * Wraps ktxTranscodeFormatString(). The returned string is static: do not free it.
 *
 * @param format The transcode target format.
 * @return A null-terminated, statically allocated string.
 * @note AI-generated documentation.
 */
API_EXPORT
const char *ris_ktxTranscodeFormatString(ktx_transcode_fmt_e format);

#if defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
// Caller-side stdio: the published Windows DLL is /MT, so its CRT cannot use a
// FILE* opened by the consumer. These wrappers run in the consumer and cross
// the DLL boundary with a custom ktxStream or a memory buffer.

static inline FILE *ris_ktx2_stdio_stream_file(ktxStream *str)
{
    return (FILE *)str->data.custom_ptr.address;
}

static inline KTX_error_code ris_ktx2_stdio_stream_read(
    ktxStream *str, void *dst, const ktx_size_t count)
{
    FILE *file = ris_ktx2_stdio_stream_file(str);
    if (fread(dst, 1, (size_t)count, file) != (size_t)count)
    {
        return feof(file) ? KTX_FILE_UNEXPECTED_EOF : KTX_FILE_READ_ERROR;
    }
    return KTX_SUCCESS;
}

static inline KTX_error_code ris_ktx2_stdio_stream_skip(
    ktxStream *str, const ktx_size_t count)
{
    FILE *file = ris_ktx2_stdio_stream_file(str);
    if (_fseeki64(file, (__int64)count, SEEK_CUR) != 0)
    {
        return KTX_FILE_SEEK_ERROR;
    }
    return KTX_SUCCESS;
}

static inline KTX_error_code ris_ktx2_stdio_stream_write(
    ktxStream *str, const void *src, const ktx_size_t size, const ktx_size_t count)
{
    FILE *file = ris_ktx2_stdio_stream_file(str);
    if (fwrite(src, (size_t)size, (size_t)count, file) != (size_t)count)
    {
        return KTX_FILE_WRITE_ERROR;
    }
    return KTX_SUCCESS;
}

static inline KTX_error_code ris_ktx2_stdio_stream_getpos(
    ktxStream *str, ktx_off_t *const offset)
{
    const __int64 pos = _ftelli64(ris_ktx2_stdio_stream_file(str));
    if (pos < 0)
    {
        return KTX_FILE_SEEK_ERROR;
    }
    *offset = (ktx_off_t)pos;
    return KTX_SUCCESS;
}

static inline KTX_error_code ris_ktx2_stdio_stream_setpos(
    ktxStream *str, const ktx_off_t offset)
{
    if (_fseeki64(ris_ktx2_stdio_stream_file(str), (__int64)offset, SEEK_SET) != 0)
    {
        return KTX_FILE_SEEK_ERROR;
    }
    return KTX_SUCCESS;
}

static inline KTX_error_code ris_ktx2_stdio_stream_getsize(
    ktxStream *str, ktx_size_t *const size)
{
    FILE *file = ris_ktx2_stdio_stream_file(str);
    const __int64 current = _ftelli64(file);
    if (current < 0 || _fseeki64(file, 0, SEEK_END) != 0)
    {
        return KTX_FILE_SEEK_ERROR;
    }
    const __int64 end = _ftelli64(file);
    if (end < 0 || _fseeki64(file, current, SEEK_SET) != 0)
    {
        return KTX_FILE_SEEK_ERROR;
    }
    *size = (ktx_size_t)end;
    return KTX_SUCCESS;
}

static inline void ris_ktx2_stdio_stream_destruct(ktxStream *str)
{
    (void)str;
}

static inline void ris_ktx2_init_stdio_stream(ktxStream *stream, FILE *file)
{
    memset(stream, 0, sizeof(*stream));
    stream->read = ris_ktx2_stdio_stream_read;
    stream->skip = ris_ktx2_stdio_stream_skip;
    stream->write = ris_ktx2_stdio_stream_write;
    stream->getpos = ris_ktx2_stdio_stream_getpos;
    stream->setpos = ris_ktx2_stdio_stream_setpos;
    stream->getsize = ris_ktx2_stdio_stream_getsize;
    stream->destruct = ris_ktx2_stdio_stream_destruct;
    stream->type = eStreamTypeCustom;
    stream->data.custom_ptr.address = file;
}

static inline KTX_error_code ris_ktxTexture2_CreateFromStdioStream(
    FILE *stdioStream,
    ktxTextureCreateFlags createFlags,
    ktxTexture2 **newTex)
{
    ktxStream stream;
    if (stdioStream == NULL || newTex == NULL)
    {
        if (newTex != NULL) *newTex = NULL;
        return KTX_INVALID_VALUE;
    }
    ris_ktx2_init_stdio_stream(&stream, stdioStream);
    return ris_ktxTexture2_CreateFromStream(&stream, createFlags, newTex);
}

static inline KTX_error_code ris_ktxTexture2_WriteToStdioStream(
    ktxTexture2 *This,
    FILE *dstsstr)
{
    ktxStream stream;
    if (This == NULL || dstsstr == NULL)
    {
        return KTX_INVALID_VALUE;
    }
    ris_ktx2_init_stdio_stream(&stream, dstsstr);
    return ris_ktxTexture2_WriteToStream(This, &stream);
}

static inline KTX_error_code ris_ktxTexture2_SetImageFromStdioStream(
    ktxTexture2 *This,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    FILE *src,
    size_t srcSize)
{
    uint8_t *bytes;
    KTX_error_code result;
    if (This == NULL || src == NULL)
    {
        return KTX_INVALID_VALUE;
    }
    bytes = (uint8_t *)malloc(srcSize == 0 ? 1 : srcSize);
    if (bytes == NULL)
    {
        return KTX_OUT_OF_MEMORY;
    }
    if (srcSize > 0 && fread(bytes, 1, srcSize, src) != srcSize)
    {
        free(bytes);
        return feof(src) ? KTX_FILE_UNEXPECTED_EOF : KTX_FILE_READ_ERROR;
    }
    result = ris_ktxTexture2_SetImageFromMemory(
        This, level, layer, faceSlice, bytes, srcSize);
    free(bytes);
    return result;
}
#endif
#ifdef __cplusplus
} // extern "C"
#endif

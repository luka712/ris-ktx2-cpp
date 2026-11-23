#pragma once

/**
 * @file ris_ktx.hpp
 * @brief Public C API of ris_ktx2: create, load, write, compress, transcode, query and upload KTX2 textures. Thin wrapper over libktx, callable from C# via P/Invoke.
 *
 * @note AI-generated documentation.
 */

#include "ktx.h"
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
 * @param outTexture      Receives the created texture pointer.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_Create(
    const ris_ktxTextureCreateInfo *createInfo,
    uint32_t storageAllocation,
    ktxTexture2 **outTexture);

/**
 * @brief Load a KTX2 texture from a file.
 * @param filename   Path to the .ktx2 file.
 * @param flags      Creation flags (e.g. KTX_TEXTURE_CREATE_NO_FLAGS).
 * @param outTexture Receives the created texture pointer.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromNamedFile(
    const char *filename,
    ktxTextureCreateFlags flags,
    ktxTexture2 **outTexture);

/**
 * @brief Load a KTX2 texture from KTX2 file bytes already in memory.
 *
 * Wraps ktxTexture2_CreateFromMemory(). The bytes are only read during the call; the caller keeps
 * ownership of the buffer and may free it afterwards.
 *
 * @param bytes      Pointer to the KTX2 file bytes.
 * @param size       Number of bytes in @p bytes.
 * @param flags      Creation flags (e.g. KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT).
 * @param outTexture Receives the created texture pointer. Destroy it with ris_ktxTexture2_Destroy().
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p bytes or @p outTexture is null or @p size is 0,
 *         or another KTX_error_code if the data is not valid KTX2.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CreateFromMemory(
    const uint8_t *bytes,
    size_t size,
    ktxTextureCreateFlags flags,
    ktxTexture2 **outTexture);

/**
 * @brief Destroy a KTX2 texture.
 * @param tex Texture to destroy.
 */
API_EXPORT
void ris_ktxTexture2_Destroy(const ktxTexture2 *tex);

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------

/**
 * @brief Write a KTX2 texture to a file.
 * @param tex     Texture to write.
 * @param dstname Destination file path.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToNamedFile(
    const ktxTexture2 *tex,
    const char *const dstname);

/**
 * @brief Serialize a KTX2 texture to a newly allocated memory block, as a complete KTX2 file.
 *
 * Wraps ktxTexture2_WriteToMemory(). The returned block is owned by the caller and must be
 * released with ris_ktxTexture2_FreeMemory().
 *
 * @param tex      Texture to write.
 * @param outBytes Receives a pointer to the allocated KTX2 file bytes.
 * @param outSize  Receives the number of bytes written to @p outBytes.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if any pointer is null, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WriteToMemory(
    const ktxTexture2 *tex,
    uint8_t **outBytes,
    size_t *outSize);

/**
 * @brief Free a memory block returned by ris_ktxTexture2_WriteToMemory().
 *
 * The block must be freed by this library because it was allocated by it (the C# side cannot
 * free it with its own allocator).
 *
 * @param bytes Pointer returned in outBytes by ris_ktxTexture2_WriteToMemory(). Null is ignored.
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_ktxTexture2_FreeMemory(uint8_t *bytes);

// ---------------------------------------------------------------------------
// Image Data Manipulation
// ---------------------------------------------------------------------------

/**
 * @brief Set image data from memory for a specific mip/array/face.
 * @param tex      Target texture.
 * @param level    Mipmap level.
 * @param layer    Array layer.
 * @param faceSlice Face or slice index.
 * @param src      Source data pointer.
 * @param srcSize  Size of source data in bytes.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_SetImageFromMemory(
    ktxTexture2 *tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    const uint8_t *src,
    size_t srcSize);

/**
 * @brief Compress a KTX2 texture with Basis Universal ETC1S using default settings.
 *
 * Wraps ktxTexture2_CompressBasis(). The images are replaced in place and the texture then needs
 * transcoding (see ris_ktxTexture2_TranscodeBasis()). Use ris_ktxTexture2_CompressBasisEx() for UASTC or
 * other settings.
 *
 * @param tex     Texture with uncompressed images to compress.
 * @param quality ETC1S quality level, range [1,255]. 0 selects the libktx default (128).
 * @return KTX_SUCCESS on success, or a KTX_error_code (e.g. KTX_INVALID_OPERATION if the texture is
 *         already compressed or supercompressed).
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressBasis(ktxTexture2 *tex, uint32_t quality);

/**
 * @brief Compress a KTX2 texture using Basis Universal.
 * @param tex    Texture to compress.
 * @param params Compression parameters.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressBasisEx(
    ktxTexture2 *tex,
    const ris_ktxBasisParams *params);

/**
    * @brief Encode and compress a ktx texture with uncompressed images to astc.
    * The images are either encoded to ASTC block-compressed format.
    * The encoded images replace the original images and the texture's fields including the DFD are modified to reflect the new state.
    * Such textures can be directly uploaded to a GPU via a graphics API.
 * @param tex pointer to the ktxTexture2 object of interest.
 * @param quality Compression quality, a value from 0 - 100. Higher=higher quality/slower speed. Lower=lower quality/faster speed. Negative values for quality are considered > 100.
 * @return KTX_SUCCESS on success, other KTX_* enum values on error.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressAstc(ktxTexture2 *tex, uint32_t quality);

/**
 * @brief Encode a KTX2 texture with uncompressed images to ASTC, using extended parameters.
 *
 * Wraps ktxTexture2_CompressAstcEx(). The images are replaced in place and the texture's vkFormat
 * becomes the matching ASTC format (e.g. VK_FORMAT_ASTC_6x6_SRGB_BLOCK).
 *
 * @param tex    Texture with uncompressed images to compress.
 * @param params Encoder settings. Start from ris_ktxAstcParams_InitDefaults().
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_CompressAstcEx(ktxTexture2 *tex, ris_ktxAstcParams *params);

/**
 * @brief Transcode a Basis Universal compressed KTX2 texture.
 * @param texture        The KTX2 texture (must need transcoding).
 * @param outputFormat   Desired transcode target format (e.g. KTX_TTF_BC7_RGBA).
 * @param transcodeFlags Transcoding flags (e.g. 0 for default).
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_TranscodeBasis(
    ktxTexture2 *texture,
    ktx_transcode_fmt_e outputFormat,
    ktx_transcode_flags transcodeFlags);

/**
 * @brief Decode ASTC block-compressed image data back to uncompressed RGBA8.
 *
 * Wraps ktxTexture2_DecodeAstc(). On success the images are replaced in place and the texture's
 * vkFormat becomes VK_FORMAT_R8G8B8A8_UNORM or VK_FORMAT_R8G8B8A8_SRGB, matching the transfer function.
 *
 * @param tex Texture holding ASTC data.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p tex is null, KTX_INVALID_OPERATION if the
 *         texture is not ASTC, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DecodeAstc(ktxTexture2 *tex);

// ---------------------------------------------------------------------------
// Compression
// ---------------------------------------------------------------------------

/**
 * Deflate the data in a ktxTexture2 object using miniz (ZLIB).
 * The texture's levelIndex, dataSize, DFD, data pointer, and supercompressionScheme
 * will all be updated after successful deflation to reflect the deflated data.
* @param texture Pointer to the ktxTexture2 object of interest.
 * @param compressionLevel Set speed vs compression ratio trade-off. Values between 1 and 9 are accepted. The lower the level the faster.
 * @return The ktx error code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DeflateZLIB(ktxTexture2 *texture,
                                           const ktx_uint32_t compressionLevel);

/**
 * Deflate the data in a ktxTexture2 object using Zstandard.
 * The texture's levelIndex, dataSize, DFD, data pointer, and supercompressionScheme will
 * all be updated after successful deflation to reflect the deflated data.
 * @param texture Pointer to the ktxTexture2 object of interest.
 * @param compressionLevel Set speed vs compression ratio trade-off. Values between 1 and 22 are accepted. The lower the level the faster. Values above 20 should be used with caution as they require more memory.
 * @return The ktx error code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_DeflateZstd(
    ktxTexture2 *texture,
    const ktx_uint32_t compressionLevel);

// ---------------------------------------------------------------------------
// Query Helpers
// ---------------------------------------------------------------------------

/**
 * @brief Get the width of the texture.
 * @param tex Texture pointer.
 * @return Texture width in pixels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetWidth(const ktxTexture2 *tex);

/**
 * @brief Get the height of the texture.
 * @param tex Texture pointer.
 * @return Texture height in pixels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetHeight(const ktxTexture2 *tex);

/**
 * @brief Get the total size of the image data, for all levels, layers and faces.
 * @param tex Texture pointer.
 * @return Size of the image data in bytes, or 0 if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
size_t ris_ktxTexture2_GetDataSize(const ktxTexture2 *tex);

/**
 * @brief Get the texture's pData pointer to the raw image data.
 *
 * Same data as ris_ktxTexture2_GetData(). The memory is owned by the texture: do not free it,
 * and do not use it after ris_ktxTexture2_Destroy().
 *
 * @param tex Texture pointer.
 * @return Pointer to the image data, or null if @p tex is null or no image data is loaded.
 * @note AI-generated documentation.
 */
API_EXPORT
unsigned char *ris_ktxTexture2_GetPData(const ktxTexture2 *tex);

/**
 * @brief Get the number of mipmap levels.
 * @param tex Texture pointer.
 * @return Number of mipmap levels.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumLevels(const ktxTexture2 *tex);

/**
 * @brief Get the number of array layers.
 *
 * This is libktx's numLayers, which is 1 for a texture that is not an array (unlike the raw
 * KTX2 header layerCount, which is 0 in that case). Use ris_ktxTexture2_IsArray() to tell them apart.
 *
 * @param tex Texture pointer.
 * @return Number of array layers, or 0 if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetNumLayers(const ktxTexture2 *tex);

/**
 * @brief Check whether the texture is an array texture.
 * @param tex Texture pointer.
 * @return 1 if the texture is an array texture, 0 otherwise or if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_IsArray(const ktxTexture2 *tex);

/**
 * @brief Get the pitch of one row of an image at a mip level.
 *
 * Wraps ktxTexture_GetRowPitch(). For block-compressed formats a row is one row of blocks.
 *
 * @param tex   Texture pointer.
 * @param level Mipmap level.
 * @return Row pitch in bytes, or 0 if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetRowPitch(const ktxTexture2 *tex, uint32_t level);

/**
 * @brief Get the size of one element of the texture's images.
 *
 * Wraps ktxTexture_GetElementSize(). An element is one texel for uncompressed formats and one
 * block for block-compressed formats.
 *
 * @param tex Texture pointer.
 * @return Element size in bytes, or 0 if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
uint32_t ris_ktxTexture2_GetElementSize(const ktxTexture2 *tex);

/**
 * @brief Get the Vulkan format of the texture.
 * @param tex Texture pointer.
 * @return VkFormat value.
 */
API_EXPORT VkFormat ris_ktxTexture2_GetVkFormat(const ktxTexture2 *tex);

/**
 * @brief Get a pointer to the raw texture data.
 * @param tex Texture pointer.
 * @return Pointer to texture data.
 */
API_EXPORT
uint8_t *ris_ktxTexture2_GetData(const ktxTexture2 *tex);

/**
 * @brief Check if the texture needs transcoding.
 * @param tex Texture pointer.
 * @return 1 if transcoding is needed, 0 otherwise.
 */
API_EXPORT
uint32_t ris_ktxTexture2_NeedsTranscoding(ktxTexture2 *tex);

/**
 * @brief Get the size of an image at a specific mip level.
 * @param tex   Texture pointer.
 * @param level Mipmap level.
 * @return Image size in bytes.
 */
API_EXPORT
size_t ris_ktxTexture2_GetImageSize(const ktxTexture2 *tex, uint32_t level);

/**
 * @brief Get the supercompression scheme used.
 * @param tex Texture pointer.
 * @return ktxSupercmpScheme value.
 */
API_EXPORT
ktxSupercmpScheme ris_ktxTexture2_GetSupercompressionScheme(ktxTexture2 *tex);

/**
 * @brief Get the offset of an image in the data block.
 * @param tex      Texture pointer.
 * @param level    Mipmap level.
 * @param layer    Array layer.
 * @param faceSlice Face or slice index.
 * @param pOffset  Receives the offset in bytes.
 * @return KTX_SUCCESS on success, or a KTX_error_code.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GetImageOffset(
    const ktxTexture2 *tex,
    uint32_t level,
    uint32_t layer,
    uint32_t faceSlice,
    size_t *pOffset);


/**
 * Retrieve the DFD color model of the images.
 * @param tex - pointer to the ktxTexture2 object of interest.
 * @return A khr_df_transfer enum value specifying the color model.
 */
API_EXPORT
khr_df_model_e ris_ktxTexture2_GetColorModel_e(ktxTexture2 *tex);

/**
 * @brief Retrieve the transfer function (OETF) of the images from the DFD.
 *
 * Wraps ktxTexture2_GetTransferFunction_e() (libktx 4.4 name of ktxTexture2_GetOETF_e()).
 * KHR_DF_TRANSFER_SRGB means sRGB-encoded color, KHR_DF_TRANSFER_LINEAR means linear.
 *
 * @param tex Texture pointer.
 * @return A khr_df_transfer_e value, or KHR_DF_TRANSFER_UNSPECIFIED if @p tex is null.
 * @note AI-generated documentation.
 */
API_EXPORT
khr_df_transfer_e ris_ktxTexture2_GetTransferFunction_e(ktxTexture2 *tex);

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
 * Wraps ktxTexture_GLUpload(). Requires a current OpenGL context. Does not transcode: call
 * ris_ktxTexture2_TranscodeBasis() first if ris_ktxTexture2_NeedsTranscoding() returns 1.
 * libktx default filters are used; a texture with one level needs GL_TEXTURE_MIN_FILTER set to
 * GL_LINEAR (or mipmaps) before it can be sampled.
 *
 * @param tex       Texture to upload.
 * @param outTexture Receives the GL texture name (GLuint). If it points to a non-zero name, that texture is used instead of a new one.
 * @param outTarget Receives the GL target (GLenum), e.g. GL_TEXTURE_2D or GL_TEXTURE_2D_ARRAY.
 * @param outGlError Receives the GL error (GLenum) when the result is KTX_GL_ERROR. May be null.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p tex, @p outTexture or @p outTarget is null,
 *         KTX_GL_ERROR on an OpenGL error, or another KTX_error_code.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_GLUpload(
    ktxTexture2 *tex,
    uint32_t *outTexture,
    uint32_t *outTarget,
    uint32_t *outGlError);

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
#ifdef __cplusplus
} // extern "C"
#endif

#pragma once

/**
 * @file ktx2_texture.hpp
 * @brief C++ RAII wrapper around Khronos libktx ktxTexture2.
 */

#include <ktx.h>
#include <stdio.h>
#include <stddef.h>
#include <cstdint>
#include <functional>
#include <stdint.h>
#include <vulkan/vulkan.h>

#include "../macros.hpp"
#include "astc_params.hpp"
#include "basis_params.hpp"
#include "color_model.hpp"
#include "ktx_error_code.hpp"
#include "primaries.hpp"
#include "supercompression_scheme.hpp"
#include "texture_create_flags.hpp"
#include "texture_create_info.hpp"
#include "texture_create_storage.hpp"
#include "transcode_flags.hpp"
#include "transcode_format.hpp"
#include "transfer_function.hpp"
#include "uastc_flags.hpp"

// Forward declarations for the friend upload functions (defined in webgpu.h and ktxvulkan.h).
struct WGPUDeviceImpl;
struct WGPUQueueImpl;
struct WGPUTextureImpl;
struct ktxVulkanDeviceInfo;
struct ktxVulkanTexture;

namespace ris_ktx2 {

/**
 * @brief Move-only RAII wrapper owning a libktx ktxTexture2 handle.
 *
 * Fallible methods return KtxErrorCode rather than throwing exceptions.
 * The owned ktxTexture2 is destroyed automatically when the Ktx2Texture is destroyed or reset.
 */
class API_EXPORT Ktx2Texture {
 public:
  /** @brief Construct an empty (invalid) texture wrapper. */
  Ktx2Texture() noexcept = default;

  /**
   * @brief Load a KTX2 texture from a file.
   *
   * Does not throw: on failure the texture stays empty, IsValid() returns false and
   * GetLastError() returns the error.
   *
   * @param file_path Path to the .ktx2 file.
   * @param create_flags Creation flags. Default TextureCreateFlags::LoadImageData.
   */
  explicit Ktx2Texture(const char* file_path,
                       TextureCreateFlags create_flags = TextureCreateFlags::LoadImageData);

  /**
   * @brief Create a new KTX2 texture.
   *
   * Does not throw: on failure the texture stays empty, IsValid() returns false and
   * GetLastError() returns the error.
   *
   * @param create_info Ktx2Texture dimensions, format and layout.
   * @param storage_allocation Whether to allocate image storage. Default TextureCreateStorage::AllocStorage.
   */
  explicit Ktx2Texture(
      const TextureCreateInfo& create_info,
      TextureCreateStorage storage_allocation = TextureCreateStorage::AllocStorage);

  /**
   * @brief Load a KTX2 texture from the bytes of a .ktx2 file in memory.
   *
   * The bytes are only read during the call. Does not throw: on failure the texture stays empty,
   * IsValid() returns false and GetLastError() returns the error.
   *
   * @param bytes KTX2 file bytes.
   * @param size Number of bytes.
   * @param create_flags Creation flags. Default TextureCreateFlags::LoadImageData.
   */
  Ktx2Texture(const uint8_t* bytes, size_t size,
              TextureCreateFlags create_flags = TextureCreateFlags::LoadImageData);

  /**
   * @brief Load a KTX2 texture from an open stdio stream.
   *
   * The stream is read from its current position and is not closed; the caller keeps ownership of
   * @p stdio_stream. Does not throw: on failure the texture stays empty, IsValid() returns false and
   * GetLastError() returns the error.
   *
   * @param stdio_stream Open stdio stream positioned at the start of the KTX2 data.
   * @param create_flags Creation flags. Default TextureCreateFlags::LoadImageData.
   * @note AI-generated documentation.
   */
  explicit Ktx2Texture(FILE* stdio_stream,
                       TextureCreateFlags create_flags = TextureCreateFlags::LoadImageData);

  /**
   * @brief Load a KTX2 texture from a libktx ktxStream (e.g. a custom in-memory stream).
   *
   * The stream is copied into the texture, so @p stream itself may be released after the call, but
   * the resource it refers to must stay valid while the texture is alive if it was created without
   * TextureCreateFlags::LoadImageData (deferred loading). Does not throw: on failure the texture
   * stays empty, IsValid() returns false and GetLastError() returns the error.
   *
   * @param stream Initialized ktxStream positioned at the start of the KTX2 data.
   * @param create_flags Creation flags. Default TextureCreateFlags::LoadImageData.
   * @note AI-generated documentation.
   */
  explicit Ktx2Texture(ktxStream* stream,
                       TextureCreateFlags create_flags = TextureCreateFlags::LoadImageData);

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
  bool IsValid() const noexcept;

  /**
   * @brief Boolean conversion equivalent to IsValid().
   * @return True if valid, false if empty.
   */
  explicit operator bool() const noexcept;

  /**
   * @brief Return the error code of the constructor that created this texture
   * (KtxErrorCode::Success if it succeeded).
   */
  KtxErrorCode GetLastError() const noexcept;

  /**
   * @brief Destroy the owned texture and leave this wrapper empty.
   * @note AI-generated documentation.
   */
  void Reset() noexcept;

  // -------------------------------------------------------------------------
  // Creation
  // -------------------------------------------------------------------------

  /**
   * @brief Create a deep copy of this texture.
   * @param out_texture Receives the copied texture on success (reset on failure).
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if this texture is empty, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode CreateCopy(Ktx2Texture& out_texture) const;

  // -------------------------------------------------------------------------
  // File & Memory I/O
  // -------------------------------------------------------------------------

  /**
   * @brief Write this texture to a .ktx2 file on disk.
   * @param dst_name Destination file path.
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if empty or @p dst_name is null, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode WriteToNamedFile(const char* dst_name) const;

  /**
   * @brief Serialize this texture into a newly allocated memory buffer.
   *
   * Free the returned buffer with Ktx2Texture::FreeMemory().
   *
   * @param bytes Receives the allocated buffer pointer.
   * @param size Receives the buffer size in bytes.
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if empty or an output pointer is null, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode WriteToMemory(uint8_t** bytes, size_t* size) const;

  /**
   * @brief Write this texture to an open stdio stream.
   *
   * Data is written at the stream's current position and the stream is not closed; the caller keeps
   * ownership of @p dst_stream.
   *
   * @param dst_stream Destination stdio stream opened for writing (or updating).
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if empty or @p dst_stream is null, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode WriteToStdioStream(FILE* dst_stream) const;

  /**
   * @brief Write this texture to a libktx ktxStream (e.g. a custom in-memory stream).
   *
   * Data is written at the stream's current position. The stream is not destructed; the caller keeps
   * ownership of @p dst_stream.
   *
   * @param dst_stream Destination ktxStream.
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if empty or @p dst_stream is null, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode WriteToStream(ktxStream* dst_stream) const;

  /**
   * @brief Free a buffer returned by WriteToMemory().
   * @param bytes Pointer returned by WriteToMemory(), or nullptr.
   * @note AI-generated documentation.
   */
  static void FreeMemory(uint8_t* bytes);

  // -------------------------------------------------------------------------
  // Image Data, Compression, Transcoding & Conversion
  // -------------------------------------------------------------------------

  /**
   * @brief Copy raw image bytes into a specific mip level, array layer, and face/slice.
   * @param level Mip level index (0 = base).
   * @param layer Array layer index.
   * @param face_slice Cubemap face or 3D depth slice index.
   * @param src Pointer to source pixel/block data.
   * @param src_size Size of @p src in bytes.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode SetImageFromMemory(uint32_t level, uint32_t layer, uint32_t face_slice,
                                  const uint8_t* src, size_t src_size);

  /**
   * @brief Copy image bytes from an open stdio stream into a specific mip level, array layer, and face/slice.
   *
   * Reads @p src_size bytes from the current position of @p src. The stream is not closed; the caller
   * keeps ownership of it.
   *
   * @param level Mip level index (0 = base).
   * @param layer Array layer index.
   * @param face_slice Cubemap face or 3D depth slice index.
   * @param src Source stdio stream positioned at the image data.
   * @param src_size Number of bytes to read from @p src.
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if empty or @p src is null, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode SetImageFromStdioStream(uint32_t level, uint32_t layer, uint32_t face_slice, FILE* src,
                                      size_t src_size);

  /**
   * @brief Compress this texture with Basis Universal (ETC1S) using a quality level.
   * @param quality Quality level in [1, 255] (0 uses libktx default).
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode CompressBasis(uint32_t quality);

  /**
   * @brief Compress this texture with Basis Universal (ETC1S or UASTC) using extended parameters.
   * @param params Basis Universal encoder settings.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode CompressBasisEx(const BasisParams& params);

  /**
   * @brief Compress this texture with ASTC using a quality level.
   * @param quality ASTC quality level.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode CompressAstc(uint32_t quality);

  /**
   * @brief Compress this texture with ASTC using extended parameters.
   * @param params ASTC encoder settings.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode CompressAstcEx(const AstcParams& params);

  /**
   * @brief Transcode Basis Universal data in this texture to a target GPU/uncompressed format.
   * @param fmt Target transcode format.
   * @param transcode_flags Optional libktx transcode flags.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode TranscodeBasis(TranscodeFormat fmt,
                              TranscodeFlags transcode_flags = TranscodeFlags::None);

  /**
   * @brief Decode an ASTC-compressed texture to uncompressed RGBA8 in place.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode DecodeAstc();

  /**
   * @brief Convert an uncompressed RGBA8 texture into a new 16-bit compact packed-format texture.
   *
   * Supported target formats: VK_FORMAT_R4G4B4A4_UNORM_PACK16, VK_FORMAT_R5G6B5_UNORM_PACK16,
   * VK_FORMAT_R5G5B5A1_UNORM_PACK16. Does not mutate this texture.
   *
   * @param vk_format Target compact VkFormat.
   * @param out_texture Receives the newly created compact texture on success (reset on failure).
   * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue for unsupported format or empty texture,
   *         KtxErrorCode::InvalidOperation if not uncompressed RGBA8, or another KtxErrorCode.
   * @note AI-generated documentation.
   */
  KtxErrorCode ConvertCompact(VkFormat vk_format, Ktx2Texture& out_texture) const;

  /**
   * @brief Apply ZLIB supercompression to this texture.
   * @param level ZLIB compression level (1-9).
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode DeflateZlib(uint32_t level);

  /**
   * @brief Apply Zstandard supercompression to this texture.
   * @param level Zstd compression level (1-22).
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode DeflateZstd(uint32_t level);

  // -------------------------------------------------------------------------
  // Queries
  // -------------------------------------------------------------------------

  /** @brief Return base mip width in texels, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetWidth() const;

  /** @brief Return base mip height in texels, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetHeight() const;

  /** @brief Return base mip depth in texels, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetDepth() const;

  /** @brief Return number of texture dimensions (1, 2, or 3), or 0 if empty. @note AI-generated documentation. */
  uint32_t GetNumDimensions() const;

  /** @brief Return true if the texture uses a block-compressed format. @note AI-generated documentation. */
  bool IsCompressed() const;

  /** @brief Return true if mipmaps are marked to be generated on upload. @note AI-generated documentation. */
  bool GetGenerateMipmaps() const;

  /** @brief Return total size of the texture's image data buffer in bytes, or 0 if empty. @note AI-generated documentation. */
  size_t GetDataSize() const;

  /** @brief Return the uncompressed size of the texture's image data in bytes, or 0 if empty. @note AI-generated documentation. */
  size_t GetDataSizeUncompressed() const;

  /**
   * @brief Load image data from the texture's underlying stream (deferred loading).
   *
   * Pass @p buffer = nullptr and @p buffer_size = 0 to load into the texture's internal storage,
   * or pass a caller-allocated buffer of at least GetDataSize() bytes.
   *
   * @param buffer Destination buffer, or nullptr to allocate internal storage.
   * @param buffer_size Size of @p buffer in bytes, or 0 when @p buffer is nullptr.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode LoadImageData(uint8_t* buffer = nullptr, size_t buffer_size = 0);

  /**
   * @brief Load deflated (supercompressed) image data without inflating.
   *
   * Intended for specialized inspection or testing scenarios; most callers should use LoadImageData().
   *
   * @param buffer Destination buffer, or nullptr to allocate internal storage.
   * @param buffer_size Size of @p buffer in bytes, or 0 when @p buffer is nullptr.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode LoadDeflatedImageData(uint8_t* buffer = nullptr, size_t buffer_size = 0);

  /** @brief Return raw pointer to the texture's image data (pData), or nullptr if empty. @note AI-generated documentation. */
  unsigned char* GetPData() const;

  /** @brief Return number of mip levels, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetNumLevels() const;

  /** @brief Return number of array layers, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetNumLayers() const;

  /** @brief Return true if this is an array texture. @note AI-generated documentation. */
  bool IsArray() const;

  /** @brief Return number of faces (6 for cubemaps, 1 otherwise), or 0 if empty. @note AI-generated documentation. */
  uint32_t GetNumFaces() const;

  /** @brief Return true if this is a cubemap texture. @note AI-generated documentation. */
  bool IsCubemap() const;

  /** @brief Return row pitch in bytes for @p level, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetRowPitch(uint32_t level) const;

  /**
   * @brief Return the size in bytes of an element of a texture's images.
   * For uncompressed textures an element is one texel. For compressed textures it is one block.
   */
  uint32_t GetElementSize() const;

  /** @brief Return the texture's VkFormat, or VK_FORMAT_UNDEFINED if empty. @note AI-generated documentation. */
  VkFormat GetVkFormat() const;

  /** @brief Return pointer to image data via ktxTexture_GetData(), or nullptr if empty. @note AI-generated documentation. */
  uint8_t* GetData() const;

  /** @brief Return true if this texture requires Basis Universal transcoding before upload. @note AI-generated documentation. */
  bool NeedsTranscoding() const;

  /** @brief Return size in bytes of one image slice at @p level, or 0 if empty. @note AI-generated documentation. */
  size_t GetImageSize(uint32_t level) const;

  /**
   * @brief Calculate & return the size in bytes of all the images in the specified mip level.
   * For arrays, this is the size of all layers in the level, for cubemaps, the size of all faces
   * in the level and for 3D textures, the size of all depth slices in the level.
   * @param level The level of interest.
   */
  size_t GetLevelSize(uint32_t level) const;

  /** @brief Return the texture's supercompression scheme, or SupercompressionScheme::None if empty. @note AI-generated documentation. */
  SupercompressionScheme GetSupercompressionScheme() const;

  /** @brief Get the byte offset of an image slice within GetData(). @note AI-generated documentation. */
  KtxErrorCode GetImageOffset(uint32_t level, uint32_t layer, uint32_t face_slice,
                              size_t* out_offset) const;

  /** @brief Return the KHR Data Format color model, or ColorModel::Unspecified if empty. @note AI-generated documentation. */
  ColorModel GetColorModel() const;

  /** @brief Return the KHR Data Format transfer function, or TransferFunction::Unspecified if empty. @note AI-generated documentation. */
  TransferFunction GetTransferFunction() const;

  /** @brief Return the KHR Data Format color primaries, or Primaries::Unspecified if empty. @note AI-generated documentation. */
  Primaries GetPrimaries() const;

  /**
   * @brief Set the KHR Data Format transfer function (OETF) in the texture's DFD.
   * @param transfer_function Transfer function value (e.g. TransferFunction::Linear or TransferFunction::Srgb).
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode SetTransferFunction(TransferFunction transfer_function);

  /**
   * @brief Set the KHR Data Format color primaries in the texture's DFD.
   * @param primaries Color primaries value (e.g. Primaries::Bt709 or Primaries::DisplayP3).
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode SetPrimaries(Primaries primaries);

  /** @brief Return true if the texture uses premultiplied alpha. @note AI-generated documentation. */
  bool GetPremultipliedAlpha() const;

  /** @brief Return number of color components in the texture format, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetNumComponents() const;

  /** @brief Query component count and per-component byte length. @note AI-generated documentation. */
  KtxErrorCode GetComponentInfo(uint32_t* num_components, uint32_t* component_byte_length) const;

  /** @brief Return pointer to the raw KHR Data Format Descriptor (DFD), or nullptr if empty. @note AI-generated documentation. */
  uint32_t* GetDfd() const;

  /** @brief Return size of the DFD in bytes, or 0 if empty or absent. @note AI-generated documentation. */
  uint32_t GetDfdSize() const;

  /** @brief Query the texture's X, Y, and Z orientation values. @note AI-generated documentation. */
  KtxErrorCode GetOrientation(ktxOrientationX* x, ktxOrientationY* y, ktxOrientationZ* z) const;

  /**
   * @brief Check whether the texture is a video texture.
   * @return True if the texture is a video texture, false otherwise or if the texture is invalid.
   * @note AI-generated documentation.
   */
  bool IsVideo() const;

  /**
   * @brief Get the duration of the video texture.
   * @return Video duration in timescale units, or 0 if the texture is invalid.
   * @note AI-generated documentation.
   */
  std::uint32_t GetDuration() const;

  /**
   * @brief Get the timescale of the video texture.
   * @return Timescale (units per second), or 0 if the texture is invalid.
   * @note AI-generated documentation.
   */
  std::uint32_t GetTimescale() const;

  /**
   * @brief Get the loop count of the video texture.
   * @return Loop count, or 0 if the texture is invalid.
   * @note AI-generated documentation.
   */
  std::uint32_t GetLoopcount() const;

  // -------------------------------------------------------------------------
  // Iteration
  // -------------------------------------------------------------------------

  /**
   * @brief Iterate over the mip levels of the texture.
   *
   * Calls @p callback once per mip level, from the smallest level to the base level. For
   * non-array cubemaps the block passed to the callback contains all faces of the level.
   * Only supported when the supercompression scheme is SupercompressionScheme::None.
   * Returning anything other than KtxErrorCode::Success from the callback stops iteration.
   *
   * @param callback Called with (mip_level, face, width, height, depth, face_lod_size, pixels).
   * @return KtxErrorCode::Success on success, the callback's error if it stops early, or an error.
   * @note AI-generated documentation.
   */
  KtxErrorCode IterateLevels(
      const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                       std::uint64_t face_lod_size, void* pixels)>& callback);

  /**
   * @brief Iterate over the levels and faces of the texture.
   *
   * Calls @p callback once per mip level, except for non-array cubemaps where it is called once
   * per face of each level. The blocks reflect how OpenGL needs the images.
   * Returning anything other than KtxErrorCode::Success from the callback stops iteration.
   *
   * @param callback Called with (mip_level, face, width, height, depth, face_lod_size, pixels).
   * @return KtxErrorCode::Success on success, the callback's error if it stops early, or an error.
   * @note AI-generated documentation.
   */
  KtxErrorCode IterateLevelFaces(
      const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                       std::uint64_t face_lod_size, void* pixels)>& callback);

  /**
   * @brief Iterate over the levels and faces of the texture while loading the image data.
   *
   * Like IterateLevelFaces(), but loads each level from the texture's source stream into a
   * temporary buffer, inflating Zstd or ZLIB supercompression first. The buffer is reused for
   * each level and freed when the function returns, so the callback must copy data it wants to
   * keep. Only valid for textures loaded from a file, memory or stream with
   * TextureCreateFlags::NoFlags.
   * Returning anything other than KtxErrorCode::Success from the callback stops iteration.
   *
   * @param callback Called with (mip_level, face, width, height, depth, face_lod_size, pixels).
   * @return KtxErrorCode::Success on success, the callback's error if it stops early, or an error.
   * @note AI-generated documentation.
   */
  KtxErrorCode IterateLoadLevelFaces(
      const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                       std::uint64_t face_lod_size, void* pixels)>& callback);

  // -------------------------------------------------------------------------
  // Key-Value Metadata
  // -------------------------------------------------------------------------

  /** @brief Add or replace a binary key-value metadata entry. @note AI-generated documentation. */
  KtxErrorCode AddKVPair(const char* key, uint32_t value_len, const void* value);

  /** @brief Add or replace a NUL-terminated UTF-8 string metadata entry. @note AI-generated documentation. */
  KtxErrorCode AddKVPairString(const char* key, const char* value);

  /** @brief Delete a key-value metadata entry by key. @note AI-generated documentation. */
  KtxErrorCode DeleteKVPair(const char* key);

  /** @brief Look up a key-value metadata entry by key. @note AI-generated documentation. */
  KtxErrorCode FindValue(const char* key, uint32_t* out_value_len, void** out_value) const;

  /** @brief Return the number of key-value metadata entries, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetKVPairCount() const;

  /** @brief Retrieve the key-value metadata entry at @p index. @note AI-generated documentation. */
  KtxErrorCode GetKVPair(uint32_t index, const char** key, uint32_t* key_len, const void** value,
                         uint32_t* value_len) const;

  /** @brief Return pointer to the raw serialized KV data buffer, or nullptr if empty. @note AI-generated documentation. */
  uint8_t* GetKVData() const;

  /** @brief Return length of the raw serialized KV data buffer in bytes, or 0 if empty. @note AI-generated documentation. */
  uint32_t GetKVDataLen() const;

  // -------------------------------------------------------------------------
  // OpenGL Upload
  // -------------------------------------------------------------------------

  /**
   * @brief Create an OpenGL / OpenGL ES texture object and upload all images.
   * @param out_texture Receives the GL texture name (or uploads into an existing non-zero name).
   * @param out_target Receives the GL texture target.
   * @param out_gl_error Optional pointer receiving any GL error code when KtxErrorCode::GlError is returned.
   * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
   * @note AI-generated documentation.
   */
  KtxErrorCode GlUpload(GLuint* out_texture, GLenum* out_target, GLenum* out_gl_error);

 private:
  explicit Ktx2Texture(ktxTexture2* texture) noexcept;
  void Reset(ktxTexture2* texture) noexcept;

  // Upload functions in the optional wgpu.hpp / vulkan.hpp headers need the native pointer.
  // Elaborated types keep this header free of WebGPU and libktx Vulkan headers.
  friend API_EXPORT KtxErrorCode WgpuUpload(Ktx2Texture& texture, ::WGPUDeviceImpl* device,
                                            ::WGPUQueueImpl* queue, uint64_t usage,
                                            ::WGPUTextureImpl** out_texture);
  friend API_EXPORT KtxErrorCode VkUpload(Ktx2Texture& texture, ::ktxVulkanDeviceInfo* vdi,
                                          ::ktxVulkanTexture* vk_texture);
  friend API_EXPORT KtxErrorCode VkUploadEx(Ktx2Texture& texture, ::ktxVulkanDeviceInfo* vdi,
                                            ::ktxVulkanTexture* vk_texture, VkImageTiling tiling,
                                            VkImageUsageFlags usage_flags,
                                            VkImageLayout final_layout);

  ktxTexture2* texture_ = nullptr;
  KtxErrorCode last_error_ = KtxErrorCode::Success;
};

/**
 * @brief Load OpenGL function pointers required by Ktx2Texture::GlUpload().
 * @param gl_get_proc_address Loader function (e.g. SDL_GL_GetProcAddress), or nullptr for default loader.
 * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode LoadOpenGL(PFNGLGETPROCADDRESS gl_get_proc_address);

/**
 * @brief Return a static human-readable string describing a KtxErrorCode.
 * @param error The error code.
 * @return Statically allocated NUL-terminated string.
 * @note AI-generated documentation.
 */
API_EXPORT const char* ErrorString(KtxErrorCode error);

/**
 * @brief Return a static human-readable string describing a SupercompressionScheme.
 * @param scheme The supercompression scheme.
 * @return Statically allocated NUL-terminated string.
 * @note AI-generated documentation.
 */
API_EXPORT const char* SupercompressionSchemeString(SupercompressionScheme scheme);

/**
 * @brief Return a static human-readable string describing a TranscodeFormat.
 * @param format The transcode target format.
 * @return Statically allocated NUL-terminated string.
 * @note AI-generated documentation.
 */
API_EXPORT const char* TranscodeFormatString(TranscodeFormat format);

}  // namespace ris_ktx2

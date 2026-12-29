// src/cpp/ktx2_texture.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API (no direct libktx calls).

#include "ris-ktx2/ktx2_texture.hpp"

#include "ris_ktx.hpp"
#include "ris_ktxBasisParams.hpp"

namespace ris_ktx2 {

static ris_ktxTextureCreateInfo ToCreateInfo(const TextureCreateInfo& create_info) {
  ris_ktxTextureCreateInfo info = ris_ktxTextureCreateInfo_InitDefaults();
  info.vkFormat = static_cast<uint32_t>(create_info.vk_format);
  info.baseWidth = create_info.base_width;
  info.baseHeight = create_info.base_height;
  info.baseDepth = create_info.base_depth;
  info.numDimensions = create_info.num_dimensions;
  info.numLevels = create_info.num_levels;
  info.numLayers = create_info.num_layers;
  info.numFaces = create_info.num_faces;
  info.isArray = create_info.is_array ? 1u : 0u;
  info.generateMipmaps = create_info.generate_mipmaps ? 1u : 0u;
  info.pDfd = create_info.p_dfd;
  return info;
}

Ktx2Texture::Ktx2Texture(ktxTexture2* texture) noexcept : texture_(texture) {}

Ktx2Texture::Ktx2Texture(const char* file_path, TextureCreateFlags create_flags) {
  last_error_ =
      file_path != nullptr
          ? static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromNamedFile(
                file_path, static_cast<ktxTextureCreateFlags>(create_flags), &texture_))
          : KtxErrorCode::InvalidValue;
}

Ktx2Texture::Ktx2Texture(const TextureCreateInfo& create_info,
                         TextureCreateStorage storage_allocation) {
  const ris_ktxTextureCreateInfo c_info = ToCreateInfo(create_info);
  last_error_ = static_cast<KtxErrorCode>(
      ris_ktxTexture2_Create(&c_info, static_cast<uint32_t>(storage_allocation), &texture_));
}

Ktx2Texture::Ktx2Texture(const uint8_t* bytes, size_t size, TextureCreateFlags create_flags) {
  last_error_ = static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromMemory(
      bytes, size, static_cast<ktxTextureCreateFlags>(create_flags), &texture_));
}

#if !defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
Ktx2Texture::Ktx2Texture(FILE* stdio_stream, TextureCreateFlags create_flags) {
  if (stdio_stream == nullptr) {
    last_error_ = KtxErrorCode::InvalidValue;
    return;
  }
  last_error_ = static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromStdioStream(
      stdio_stream, static_cast<ktxTextureCreateFlags>(create_flags), &texture_));
}
#endif

Ktx2Texture::Ktx2Texture(ktxStream* stream, TextureCreateFlags create_flags) {
  if (stream == nullptr) {
    last_error_ = KtxErrorCode::InvalidValue;
    return;
  }
  last_error_ = static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromStream(
      stream, static_cast<ktxTextureCreateFlags>(create_flags), &texture_));
}

Ktx2Texture::~Ktx2Texture() { Reset(); }

Ktx2Texture::Ktx2Texture(Ktx2Texture&& other) noexcept
    : texture_(other.texture_), last_error_(other.last_error_) {
  other.texture_ = nullptr;
}

Ktx2Texture& Ktx2Texture::operator=(Ktx2Texture&& other) noexcept {
  if (this != &other) {
    Reset(other.texture_);
    last_error_ = other.last_error_;
    other.texture_ = nullptr;
  }
  return *this;
}

bool Ktx2Texture::IsValid() const noexcept { return texture_ != nullptr; }
Ktx2Texture::operator bool() const noexcept { return texture_ != nullptr; }
KtxErrorCode Ktx2Texture::GetLastError() const noexcept { return last_error_; }

void Ktx2Texture::Reset() noexcept { Reset(nullptr); }

void Ktx2Texture::Reset(ktxTexture2* texture) noexcept {
  if (texture_ != nullptr) {
    ris_ktxTexture2_Destroy(texture_);
  }
  texture_ = texture;
}

// Creation

KtxErrorCode Ktx2Texture::CreateCopy(Ktx2Texture& out_texture) const {
  out_texture.Reset();
  if (texture_ == nullptr) {
    out_texture.last_error_ = KtxErrorCode::InvalidValue;
    return KtxErrorCode::InvalidValue;
  }
  ktxTexture2* raw = nullptr;
  KTX_error_code result = ris_ktxTexture2_CreateCopy(texture_, &raw);
  if (result == KTX_SUCCESS) {
    out_texture.Reset(raw);
  }
  out_texture.last_error_ = static_cast<KtxErrorCode>(result);
  return static_cast<KtxErrorCode>(result);
}

// File & Memory I/O

KtxErrorCode Ktx2Texture::WriteToNamedFile(const char* dst_name) const {
  if (texture_ == nullptr || dst_name == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToNamedFile(texture_, dst_name));
}

KtxErrorCode Ktx2Texture::WriteToMemory(uint8_t** bytes, size_t* size) const {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToMemory(texture_, bytes, size));
}

#if !defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
KtxErrorCode Ktx2Texture::WriteToStdioStream(FILE* dst_stream) const {
  if (texture_ == nullptr || dst_stream == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToStdioStream(texture_, dst_stream));
}
#endif

KtxErrorCode Ktx2Texture::WriteToStream(ktxStream* dst_stream) const {
  if (texture_ == nullptr || dst_stream == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToStream(texture_, dst_stream));
}

void Ktx2Texture::FreeMemory(uint8_t* bytes) { ris_ktxTexture2_FreeMemory(bytes); }

// Image Data, Compression, Transcoding & Conversion

KtxErrorCode Ktx2Texture::SetImageFromMemory(uint32_t level, uint32_t layer, uint32_t face_slice,
                                             const uint8_t* src, size_t src_size) {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_SetImageFromMemory(texture_, level, layer, face_slice, src, src_size));
}

#if !defined(RIS_KTX2_WINDOWS_SHARED_CONSUMER)
KtxErrorCode Ktx2Texture::SetImageFromStdioStream(uint32_t level, uint32_t layer,
                                                 uint32_t face_slice, FILE* src, size_t src_size) {
  if (texture_ == nullptr || src == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_SetImageFromStdioStream(texture_, level, layer, face_slice, src, src_size));
}
#endif

KtxErrorCode Ktx2Texture::CompressBasis(uint32_t quality) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressBasis(texture_, quality));
}

KtxErrorCode Ktx2Texture::CompressBasisEx(const BasisParams& params) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  ris_ktxBasisParams copy = ris_ktxBasisParams_InitDefaults();
  copy.compressionLevel = params.compression_level;
  copy.qualityLevel = params.quality_level;
  copy.normalMap = params.normal_map ? 1u : 0u;
  copy.threadCount = params.thread_count;
  copy.uastc = params.uastc ? 1u : 0u;
  copy.uastcFlags = static_cast<ktx_pack_uastc_flag_bits_e>(params.uastc_flags);
  copy.uastcRDO = params.uastc_rdo ? 1u : 0u;
  copy.uastcRDOQualityScalar = params.uastc_rdo_quality_scalar;
  copy.verbose = params.verbose ? 1u : 0u;
  for (int i = 0; i < 4; ++i) {
    copy.inputSwizzle[i] = params.input_swizzle[i];
  }
  copy.maxEndpoints = params.max_endpoints;
  copy.endpointRDOThreshold = params.endpoint_rdo_threshold;
  copy.maxSelectors = params.max_selectors;
  copy.selectorRDOThreshold = params.selector_rdo_threshold;
  copy.noEndpointRDO = params.no_endpoint_rdo ? 1u : 0u;
  copy.noSelectorRDO = params.no_selector_rdo ? 1u : 0u;
  copy.separateRGToRGB_A = params.separate_rg_to_rgb_a ? 1u : 0u;
  copy.preSwizzle = params.pre_swizzle ? 1u : 0u;
  copy.uastcRDODictSize = params.uastc_rdo_dict_size;
  copy.uastcRDOMaxSmoothBlockErrorScale = params.uastc_rdo_max_smooth_block_error_scale;
  copy.uastcRDOMaxSmoothBlockStdDev = params.uastc_rdo_max_smooth_block_std_dev;
  copy.uastcRDODontFavorSimplerModes = params.uastc_rdo_dont_favor_simpler_modes ? 1u : 0u;
  copy.uastcRDONoMultithreading = params.uastc_rdo_no_multithreading ? 1u : 0u;
  copy.noSSE = params.no_sse ? 1u : 0u;
  return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressBasisEx(texture_, &copy));
}

KtxErrorCode Ktx2Texture::CompressAstc(uint32_t quality) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressAstc(texture_, quality));
}

KtxErrorCode Ktx2Texture::CompressAstcEx(const AstcParams& params) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  ris_ktxAstcParams copy = ris_ktxAstcParams_InitDefaults();
  copy.qualityLevel = static_cast<ktx_pack_astc_quality_levels_e>(params.quality_level);
  copy.verbose = params.verbose ? 1u : 0u;
  copy.blockDimension = static_cast<ktx_pack_astc_block_dimension_e>(params.block_dimension);
  for (int i = 0; i < 4; ++i) {
    copy.inputSwizzle[i] = params.input_swizzle[i];
  }
  copy.mode = static_cast<ktx_pack_astc_encoder_mode_e>(params.mode);
  copy.normalMap = params.normal_map ? 1u : 0u;
  copy.threadCount = params.thread_count;
  copy.perceptual = params.perceptual ? 1u : 0u;
  return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressAstcEx(texture_, &copy));
}

KtxErrorCode Ktx2Texture::TranscodeBasis(TranscodeFormat fmt, TranscodeFlags transcode_flags) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_TranscodeBasis(
      texture_, static_cast<ktx_transcode_fmt_e>(fmt),
      static_cast<ktx_transcode_flags>(transcode_flags)));
}

KtxErrorCode Ktx2Texture::DecodeAstc() {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_DecodeAstc(texture_));
}

KtxErrorCode Ktx2Texture::ConvertCompact(VkFormat vk_format, Ktx2Texture& out_texture) const {
  out_texture.Reset();
  ktxTexture2* raw = nullptr;
  KTX_error_code result = ris_ktxTexture2_ConvertCompact(texture_, vk_format, &raw);
  if (result == KTX_SUCCESS) {
    out_texture.Reset(raw);
  }
  out_texture.last_error_ = static_cast<KtxErrorCode>(result);
  return static_cast<KtxErrorCode>(result);
}

KtxErrorCode Ktx2Texture::DeflateZlib(uint32_t level) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_DeflateZLIB(texture_, level));
}

KtxErrorCode Ktx2Texture::DeflateZstd(uint32_t level) {
  if (texture_ == nullptr) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_DeflateZstd(texture_, level));
}

// Queries

uint32_t Ktx2Texture::GetWidth() const { return ris_ktxTexture2_GetWidth(texture_); }
uint32_t Ktx2Texture::GetHeight() const { return ris_ktxTexture2_GetHeight(texture_); }
uint32_t Ktx2Texture::GetDepth() const { return ris_ktxTexture2_GetDepth(texture_); }
uint32_t Ktx2Texture::GetNumDimensions() const {
  return ris_ktxTexture2_GetNumDimensions(texture_);
}
bool Ktx2Texture::IsCompressed() const { return ris_ktxTexture2_IsCompressed(texture_) != 0; }
bool Ktx2Texture::GetGenerateMipmaps() const {
  return ris_ktxTexture2_GetGenerateMipmaps(texture_) != 0;
}
size_t Ktx2Texture::GetDataSize() const { return ris_ktxTexture2_GetDataSize(texture_); }
size_t Ktx2Texture::GetDataSizeUncompressed() const {
  return ris_ktxTexture2_GetDataSizeUncompressed(texture_);
}

KtxErrorCode Ktx2Texture::LoadImageData(uint8_t* buffer, size_t buffer_size) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_LoadImageData(texture_, buffer, buffer_size));
}

KtxErrorCode Ktx2Texture::LoadDeflatedImageData(uint8_t* buffer, size_t buffer_size) {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_LoadDeflatedImageData(texture_, buffer, buffer_size));
}

unsigned char* Ktx2Texture::GetPData() const { return ris_ktxTexture2_GetPData(texture_); }
uint32_t Ktx2Texture::GetNumLevels() const { return ris_ktxTexture2_GetNumLevels(texture_); }
uint32_t Ktx2Texture::GetNumLayers() const { return ris_ktxTexture2_GetNumLayers(texture_); }
bool Ktx2Texture::IsArray() const { return ris_ktxTexture2_IsArray(texture_) != 0; }
uint32_t Ktx2Texture::GetNumFaces() const { return ris_ktxTexture2_GetNumFaces(texture_); }
bool Ktx2Texture::IsCubemap() const { return ris_ktxTexture2_IsCubemap(texture_) != 0; }
uint32_t Ktx2Texture::GetRowPitch(uint32_t level) const {
  return ris_ktxTexture2_GetRowPitch(texture_, level);
}
uint32_t Ktx2Texture::GetElementSize() const { return ris_ktxTexture2_GetElementSize(texture_); }
VkFormat Ktx2Texture::GetVkFormat() const { return ris_ktxTexture2_GetVkFormat(texture_); }
uint8_t* Ktx2Texture::GetData() const { return ris_ktxTexture2_GetData(texture_); }
bool Ktx2Texture::NeedsTranscoding() const {
  return ris_ktxTexture2_NeedsTranscoding(texture_) != 0;
}
size_t Ktx2Texture::GetImageSize(uint32_t level) const {
  return ris_ktxTexture2_GetImageSize(texture_, level);
}
size_t Ktx2Texture::GetLevelSize(uint32_t level) const {
  return ris_ktxTexture2_GetLevelSize(texture_, level);
}

SupercompressionScheme Ktx2Texture::GetSupercompressionScheme() const {
  return static_cast<SupercompressionScheme>(ris_ktxTexture2_GetSupercompressionScheme(texture_));
}

KtxErrorCode Ktx2Texture::GetImageOffset(uint32_t level, uint32_t layer, uint32_t face_slice,
                                         size_t* out_offset) const {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_GetImageOffset(texture_, level, layer, face_slice, out_offset));
}

ColorModel Ktx2Texture::GetColorModel() const {
  if (texture_ == nullptr) {
    return ColorModel::Unspecified;
  }
  return static_cast<ColorModel>(ris_ktxTexture2_GetColorModel_e(texture_));
}

TransferFunction Ktx2Texture::GetTransferFunction() const {
  return static_cast<TransferFunction>(ris_ktxTexture2_GetTransferFunction_e(texture_));
}

Primaries Ktx2Texture::GetPrimaries() const {
  return static_cast<Primaries>(ris_ktxTexture2_GetPrimaries_e(texture_));
}

KtxErrorCode Ktx2Texture::SetTransferFunction(TransferFunction transfer_function) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_SetTransferFunction(
      texture_, static_cast<khr_df_transfer_e>(transfer_function)));
}

KtxErrorCode Ktx2Texture::SetPrimaries(Primaries primaries) {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_SetPrimaries(texture_, static_cast<khr_df_primaries_e>(primaries)));
}

bool Ktx2Texture::GetPremultipliedAlpha() const {
  return ris_ktxTexture2_GetPremultipliedAlpha(texture_) != 0;
}
uint32_t Ktx2Texture::GetNumComponents() const {
  return ris_ktxTexture2_GetNumComponents(texture_);
}

KtxErrorCode Ktx2Texture::GetComponentInfo(uint32_t* num_components,
                                           uint32_t* component_byte_length) const {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_GetComponentInfo(texture_, num_components, component_byte_length));
}

uint32_t* Ktx2Texture::GetDfd() const { return ris_ktxTexture2_GetDfd(texture_); }
uint32_t Ktx2Texture::GetDfdSize() const { return ris_ktxTexture2_GetDfdSize(texture_); }

KtxErrorCode Ktx2Texture::GetOrientation(ktxOrientationX* x, ktxOrientationY* y,
                                         ktxOrientationZ* z) const {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_GetOrientation(texture_, x, y, z));
}

// Key-Value Metadata

KtxErrorCode Ktx2Texture::AddKVPair(const char* key, uint32_t value_len, const void* value) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_AddKVPair(texture_, key, value_len, value));
}

KtxErrorCode Ktx2Texture::AddKVPairString(const char* key, const char* value) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_AddKVPairString(texture_, key, value));
}

KtxErrorCode Ktx2Texture::DeleteKVPair(const char* key) {
  return static_cast<KtxErrorCode>(ris_ktxTexture2_DeleteKVPair(texture_, key));
}

KtxErrorCode Ktx2Texture::FindValue(const char* key, uint32_t* out_value_len,
                                    void** out_value) const {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_FindValue(texture_, key, out_value_len, out_value));
}

uint32_t Ktx2Texture::GetKVPairCount() const { return ris_ktxTexture2_GetKVPairCount(texture_); }

KtxErrorCode Ktx2Texture::GetKVPair(uint32_t index, const char** key, uint32_t* key_len,
                                    const void** value, uint32_t* value_len) const {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_GetKVPair(texture_, index, key, key_len, value, value_len));
}

uint8_t* Ktx2Texture::GetKVData() const { return ris_ktxTexture2_GetKVData(texture_); }
uint32_t Ktx2Texture::GetKVDataLen() const { return ris_ktxTexture2_GetKVDataLen(texture_); }

// OpenGL Upload

KtxErrorCode Ktx2Texture::GlUpload(GLuint* out_texture, GLenum* out_target, GLenum* out_gl_error) {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_GLUpload(texture_, out_texture, out_target, out_gl_error));
}

// Free Functions

KtxErrorCode LoadOpenGL(PFNGLGETPROCADDRESS gl_get_proc_address) {
  return static_cast<KtxErrorCode>(ris_ktxLoadOpenGL(gl_get_proc_address));
}

const char* ErrorString(KtxErrorCode error) {
  return ris_ktxErrorString(static_cast<KTX_error_code>(error));
}

bool Ktx2Texture::IsVideo() const { return ris_ktxTexture2_IsVideo(texture_) != 0; }
std::uint32_t Ktx2Texture::GetDuration() const { return ris_ktxTexture2_GetDuration(texture_); }
std::uint32_t Ktx2Texture::GetTimescale() const { return ris_ktxTexture2_GetTimescale(texture_); }
std::uint32_t Ktx2Texture::GetLoopcount() const { return ris_ktxTexture2_GetLoopcount(texture_); }

// Iteration

namespace {

// Forwards libktx's C callback to the std::function passed as userdata.
KTX_error_code IterateTrampoline(int mip_level, int face, int width, int height, int depth,
                                 ktx_uint64_t face_lod_size, void* pixels, void* userdata) {
  const auto& callback = *static_cast<const std::function<KtxErrorCode(
      int, int, int, int, int, std::uint64_t, void*)>*>(userdata);
  return static_cast<KTX_error_code>(
      callback(mip_level, face, width, height, depth, face_lod_size, pixels));
}

}  // namespace

KtxErrorCode Ktx2Texture::IterateLevels(
    const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                     std::uint64_t face_lod_size, void* pixels)>& callback) {
  if (!callback) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_IterateLevels(
      texture_, &IterateTrampoline, const_cast<void*>(static_cast<const void*>(&callback))));
}

KtxErrorCode Ktx2Texture::IterateLevelFaces(
    const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                     std::uint64_t face_lod_size, void* pixels)>& callback) {
  if (!callback) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_IterateLevelFaces(
      texture_, &IterateTrampoline, const_cast<void*>(static_cast<const void*>(&callback))));
}

KtxErrorCode Ktx2Texture::IterateLoadLevelFaces(
    const std::function<KtxErrorCode(int mip_level, int face, int width, int height, int depth,
                                     std::uint64_t face_lod_size, void* pixels)>& callback) {
  if (!callback) {
    return KtxErrorCode::InvalidValue;
  }
  return static_cast<KtxErrorCode>(ris_ktxTexture2_IterateLoadLevelFaces(
      texture_, &IterateTrampoline, const_cast<void*>(static_cast<const void*>(&callback))));
}

const char* SupercompressionSchemeString(SupercompressionScheme scheme) {
  return ris_ktxSupercompressionSchemeString(static_cast<ktxSupercmpScheme>(scheme));
}

const char* TranscodeFormatString(TranscodeFormat format) {
  return ris_ktxTranscodeFormatString(static_cast<ktx_transcode_fmt_e>(format));
}

}  // namespace ris_ktx2

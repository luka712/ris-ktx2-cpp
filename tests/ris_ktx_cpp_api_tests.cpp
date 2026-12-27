#include <catch2/catch_test_macros.hpp>
#include <ris-ktx2/ris_ktx2.hpp>
#include <ris-ktx2/wgpu.hpp>
#include <ris-ktx2/vulkan.hpp>
#include <ris_ktxTextureCreateInfo.hpp>
#include <ris_ktxAstcParams.hpp>
#include <ris_ktx.hpp>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("cpp - default constructed Ktx2Texture is empty and safe to query", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture tex;
    REQUIRE_FALSE(tex.IsValid());
    REQUIRE_FALSE(static_cast<bool>(tex));
    REQUIRE(tex.GetWidth() == 0);
    REQUIRE(tex.GetHeight() == 0);
    REQUIRE(tex.GetDepth() == 0);
    REQUIRE(tex.GetNumDimensions() == 0);
    REQUIRE(tex.GetNumLevels() == 0);
    REQUIRE(tex.GetNumLayers() == 0);
    REQUIRE(tex.GetNumFaces() == 0);
    REQUIRE(tex.GetDataSize() == 0);
    REQUIRE(tex.GetData() == nullptr);
    REQUIRE(tex.GetPData() == nullptr);
    REQUIRE(tex.GetVkFormat() == VK_FORMAT_UNDEFINED);
    REQUIRE_FALSE(tex.IsCompressed());
    REQUIRE_FALSE(tex.IsArray());
    REQUIRE_FALSE(tex.IsCubemap());
    REQUIRE_FALSE(tex.NeedsTranscoding());
    REQUIRE(tex.GetSupercompressionScheme() == ris_ktx2::SupercompressionScheme::None);
    REQUIRE(tex.GetKVPairCount() == 0);
    REQUIRE(tex.GetDfd() == nullptr);
    REQUIRE(tex.GetDfdSize() == 0);

    size_t offset = 0;
    REQUIRE(tex.GetImageOffset(0, 0, 0, &offset) == ris_ktx2::KtxErrorCode::InvalidValue);
    ris_ktx2::Ktx2Texture copy;
    REQUIRE(tex.CreateCopy(copy) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(tex.ConvertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16, copy) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(tex.WriteToNamedFile("should_not_exist.ktx2") == ris_ktx2::KtxErrorCode::InvalidValue);
}

TEST_CASE("cpp - TextureCreateInfo default constructor matches InitDefaults", "[cpp][TextureCreateInfo]")
{
    ris_ktx2::TextureCreateInfo info;
    const ris_ktxTextureCreateInfo c = ris_ktxTextureCreateInfo_InitDefaults();
    REQUIRE(info.vk_format == VK_FORMAT_UNDEFINED);
    REQUIRE(static_cast<uint32_t>(info.vk_format) == c.vkFormat);
    REQUIRE(info.base_width == 0);
    REQUIRE(info.base_height == 0);
    REQUIRE(info.base_depth == 1);
    REQUIRE(info.num_dimensions == 2);
    REQUIRE(info.num_levels == 1);
    REQUIRE(info.num_layers == 1);
    REQUIRE(info.num_faces == 1);
    REQUIRE(info.is_array == false);
    REQUIRE(info.generate_mipmaps == false);
    REQUIRE(info.base_depth == c.baseDepth);
    REQUIRE(info.num_dimensions == c.numDimensions);
    REQUIRE(info.num_levels == c.numLevels);
    REQUIRE(info.num_layers == c.numLayers);
    REQUIRE(info.num_faces == c.numFaces);
}

TEST_CASE("cpp - TextureCreateFlags values match libktx and combine", "[cpp][TextureCreateFlags]")
{
    using ris_ktx2::TextureCreateFlags;
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::NoFlags) == KTX_TEXTURE_CREATE_NO_FLAGS);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::LoadImageData) == KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::RawKvData) == KTX_TEXTURE_CREATE_RAW_KVDATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::SkipKvData) == KTX_TEXTURE_CREATE_SKIP_KVDATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::CheckGltfBasisu) == KTX_TEXTURE_CREATE_CHECK_GLTF_BASISU_BIT);

    TextureCreateFlags flags = TextureCreateFlags::LoadImageData | TextureCreateFlags::SkipKvData;
    REQUIRE(static_cast<uint32_t>(flags) == 0x05u);
    REQUIRE((flags & TextureCreateFlags::SkipKvData) == TextureCreateFlags::SkipKvData);
    REQUIRE((flags & TextureCreateFlags::RawKvData) == TextureCreateFlags::NoFlags);
    flags |= TextureCreateFlags::CheckGltfBasisu;
    REQUIRE(static_cast<uint32_t>(flags) == 0x0Du);

    REQUIRE(static_cast<uint32_t>(ris_ktx2::TextureCreateStorage::NoStorage) == KTX_TEXTURE_CREATE_NO_STORAGE);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TextureCreateStorage::AllocStorage) == KTX_TEXTURE_CREATE_ALLOC_STORAGE);

    ris_ktx2::Ktx2Texture tex("test_files/test_basis_uastc.ktx2", TextureCreateFlags::LoadImageData | TextureCreateFlags::SkipKvData);
    REQUIRE(tex.IsValid());
}

TEST_CASE("cpp - AstcParams default constructor matches InitDefaults", "[cpp][AstcParams]")
{
    ris_ktx2::AstcParams p;
    const ris_ktxAstcParams c = ris_ktxAstcParams_InitDefaults();
    REQUIRE(static_cast<uint32_t>(p.quality_level) == static_cast<uint32_t>(c.qualityLevel));
    REQUIRE(p.verbose == (c.verbose != 0));
    REQUIRE(static_cast<uint32_t>(p.block_dimension) == static_cast<uint32_t>(c.blockDimension));
    REQUIRE(std::memcmp(p.input_swizzle, c.inputSwizzle, 4) == 0);
    REQUIRE(static_cast<uint32_t>(p.mode) == static_cast<uint32_t>(c.mode));
    REQUIRE(p.normal_map == (c.normalMap != 0));
    REQUIRE(p.thread_count == c.threadCount);
    REQUIRE(p.quality_level == ris_ktx2::AstcQualityLevel::Fastest);
    REQUIRE(p.block_dimension == ris_ktx2::AstcBlockDimension::D4x4);
    REQUIRE(p.mode == ris_ktx2::AstcEncoderMode::Default);
}

TEST_CASE("cpp - AstcEncoderMode values match ktx_pack_astc_encoder_mode_e", "[cpp][AstcParams][AstcEncoderMode]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::Default) == KTX_PACK_ASTC_ENCODER_MODE_DEFAULT);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::Ldr) == KTX_PACK_ASTC_ENCODER_MODE_LDR);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::Hdr) == KTX_PACK_ASTC_ENCODER_MODE_HDR);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::Max) == KTX_PACK_ASTC_ENCODER_MODE_MAX);
}

TEST_CASE("cpp - AstcQualityLevel values match ktx_pack_astc_quality_levels_e", "[cpp][AstcParams][AstcQualityLevel]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Fastest) == KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Fast) == KTX_PACK_ASTC_QUALITY_LEVEL_FAST);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Medium) == KTX_PACK_ASTC_QUALITY_LEVEL_MEDIUM);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Thorough) == KTX_PACK_ASTC_QUALITY_LEVEL_THOROUGH);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Exhaustive) == KTX_PACK_ASTC_QUALITY_LEVEL_EXHAUSTIVE);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcQualityLevel::Max) == KTX_PACK_ASTC_QUALITY_LEVEL_MAX);
}

TEST_CASE("cpp - AstcBlockDimension values match ktx_pack_astc_block_dimension_e", "[cpp][AstcParams][AstcBlockDimension]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D4x4) == KTX_PACK_ASTC_BLOCK_DIMENSION_4x4);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D5x4) == KTX_PACK_ASTC_BLOCK_DIMENSION_5x4);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D5x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_5x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D6x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_6x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D6x6) == KTX_PACK_ASTC_BLOCK_DIMENSION_6x6);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D8x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_8x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D8x6) == KTX_PACK_ASTC_BLOCK_DIMENSION_8x6);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D10x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_10x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D10x6) == KTX_PACK_ASTC_BLOCK_DIMENSION_10x6);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D8x8) == KTX_PACK_ASTC_BLOCK_DIMENSION_8x8);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D10x8) == KTX_PACK_ASTC_BLOCK_DIMENSION_10x8);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D10x10) == KTX_PACK_ASTC_BLOCK_DIMENSION_10x10);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D12x10) == KTX_PACK_ASTC_BLOCK_DIMENSION_12x10);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D12x12) == KTX_PACK_ASTC_BLOCK_DIMENSION_12x12);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D3x3x3) == KTX_PACK_ASTC_BLOCK_DIMENSION_3x3x3);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D4x3x3) == KTX_PACK_ASTC_BLOCK_DIMENSION_4x3x3);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D4x4x3) == KTX_PACK_ASTC_BLOCK_DIMENSION_4x4x3);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D4x4x4) == KTX_PACK_ASTC_BLOCK_DIMENSION_4x4x4);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D5x4x4) == KTX_PACK_ASTC_BLOCK_DIMENSION_5x4x4);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D5x5x4) == KTX_PACK_ASTC_BLOCK_DIMENSION_5x5x4);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D5x5x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_5x5x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D6x5x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_6x5x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D6x6x5) == KTX_PACK_ASTC_BLOCK_DIMENSION_6x6x5);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::D6x6x6) == KTX_PACK_ASTC_BLOCK_DIMENSION_6x6x6);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcBlockDimension::Max) == KTX_PACK_ASTC_BLOCK_DIMENSION_MAX);
}

TEST_CASE("cpp - TranscodeFlags and TranscodeFormat values match libktx", "[cpp][Transcode]")
{
    using ris_ktx2::TranscodeFlags;
    using ris_ktx2::TranscodeFormat;
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::None) == 0u);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::PvrtcDecodeToNextPow2) == KTX_TF_PVRTC_DECODE_TO_NEXT_POW2);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::TranscodeAlphaDataToOpaqueFormats) == KTX_TF_TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::HighQuality) == KTX_TF_HIGH_QUALITY);
    TranscodeFlags f = TranscodeFlags::HighQuality | TranscodeFlags::PvrtcDecodeToNextPow2;
    REQUIRE(static_cast<uint32_t>(f) == 34u);
    REQUIRE((f & TranscodeFlags::HighQuality) == TranscodeFlags::HighQuality);
    REQUIRE((f & TranscodeFlags::TranscodeAlphaDataToOpaqueFormats) == TranscodeFlags::None);
    f |= TranscodeFlags::TranscodeAlphaDataToOpaqueFormats;
    REQUIRE(static_cast<uint32_t>(f) == 38u);

    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ETC1_RGB) == KTX_TTF_ETC1_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ETC2_RGBA) == KTX_TTF_ETC2_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC1_RGB) == KTX_TTF_BC1_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC3_RGBA) == KTX_TTF_BC3_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC4_R) == KTX_TTF_BC4_R);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC5_RG) == KTX_TTF_BC5_RG);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC7_RGBA) == KTX_TTF_BC7_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::PVRTC1_4_RGB) == KTX_TTF_PVRTC1_4_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::PVRTC1_4_RGBA) == KTX_TTF_PVRTC1_4_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ASTC_4x4_RGBA) == KTX_TTF_ASTC_4x4_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::RGBA32) == KTX_TTF_RGBA32);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::RGB565) == KTX_TTF_RGB565);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BGR565) == KTX_TTF_BGR565);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::RGBA4444) == KTX_TTF_RGBA4444);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::PVRTC2_4_RGB) == KTX_TTF_PVRTC2_4_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::PVRTC2_4_RGBA) == KTX_TTF_PVRTC2_4_RGBA);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ETC2_EAC_R11) == KTX_TTF_ETC2_EAC_R11);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ETC2_EAC_RG11) == KTX_TTF_ETC2_EAC_RG11);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ETC) == KTX_TTF_ETC);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC1_OR_3) == KTX_TTF_BC1_OR_3);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::NOSELECTION) == KTX_TTF_NOSELECTION);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC7_M6_RGB) == KTX_TTF_BC7_M6_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC7_M5_RGBA) == KTX_TTF_BC7_M5_RGBA);
}

TEST_CASE("cpp - SupercompressionScheme, ColorModel, TransferFunction and Primaries values match libktx", "[cpp][Enums]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::None) == static_cast<uint32_t>(KTX_SS_NONE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BasisLz) == static_cast<uint32_t>(KTX_SS_BASIS_LZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::Zstd) == static_cast<uint32_t>(KTX_SS_ZSTD));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::Zlib) == static_cast<uint32_t>(KTX_SS_ZLIB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BeginRange) == static_cast<uint32_t>(KTX_SS_BEGIN_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::EndRange) == static_cast<uint32_t>(KTX_SS_END_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BeginVendorRange) == static_cast<uint32_t>(KTX_SS_BEGIN_VENDOR_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::EndVendorRange) == static_cast<uint32_t>(KTX_SS_END_VENDOR_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BeginReserved) == static_cast<uint32_t>(KTX_SS_BEGIN_RESERVED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Unspecified) == static_cast<uint32_t>(KHR_DF_MODEL_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::RgbSda) == static_cast<uint32_t>(KHR_DF_MODEL_RGBSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YuvSda) == static_cast<uint32_t>(KHR_DF_MODEL_YUVSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YiqSda) == static_cast<uint32_t>(KHR_DF_MODEL_YIQSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::LabSda) == static_cast<uint32_t>(KHR_DF_MODEL_LABSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Cmyka) == static_cast<uint32_t>(KHR_DF_MODEL_CMYKA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Xyzw) == static_cast<uint32_t>(KHR_DF_MODEL_XYZW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HsvaAng) == static_cast<uint32_t>(KHR_DF_MODEL_HSVA_ANG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HslaAng) == static_cast<uint32_t>(KHR_DF_MODEL_HSLA_ANG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HsvaHex) == static_cast<uint32_t>(KHR_DF_MODEL_HSVA_HEX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HslaHex) == static_cast<uint32_t>(KHR_DF_MODEL_HSLA_HEX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Ycgcoa) == static_cast<uint32_t>(KHR_DF_MODEL_YCGCOA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Yccbccrc) == static_cast<uint32_t>(KHR_DF_MODEL_YCCBCCRC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Ictcp) == static_cast<uint32_t>(KHR_DF_MODEL_ICTCP));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::CieXyz) == static_cast<uint32_t>(KHR_DF_MODEL_CIEXYZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::CieXyy) == static_cast<uint32_t>(KHR_DF_MODEL_CIEXYY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt1a) == static_cast<uint32_t>(KHR_DF_MODEL_DXT1A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc1a) == static_cast<uint32_t>(KHR_DF_MODEL_BC1A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt2) == static_cast<uint32_t>(KHR_DF_MODEL_DXT2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt3) == static_cast<uint32_t>(KHR_DF_MODEL_DXT3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc2) == static_cast<uint32_t>(KHR_DF_MODEL_BC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt4) == static_cast<uint32_t>(KHR_DF_MODEL_DXT4));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt5) == static_cast<uint32_t>(KHR_DF_MODEL_DXT5));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc3) == static_cast<uint32_t>(KHR_DF_MODEL_BC3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Ati1n) == static_cast<uint32_t>(KHR_DF_MODEL_ATI1N));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxt5a) == static_cast<uint32_t>(KHR_DF_MODEL_DXT5A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc4) == static_cast<uint32_t>(KHR_DF_MODEL_BC4));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Ati2nXy) == static_cast<uint32_t>(KHR_DF_MODEL_ATI2N_XY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Dxn) == static_cast<uint32_t>(KHR_DF_MODEL_DXN));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc5) == static_cast<uint32_t>(KHR_DF_MODEL_BC5));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc6h) == static_cast<uint32_t>(KHR_DF_MODEL_BC6H));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Bc7) == static_cast<uint32_t>(KHR_DF_MODEL_BC7));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Etc1) == static_cast<uint32_t>(KHR_DF_MODEL_ETC1));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Etc2) == static_cast<uint32_t>(KHR_DF_MODEL_ETC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Astc) == static_cast<uint32_t>(KHR_DF_MODEL_ASTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Etc1s) == static_cast<uint32_t>(KHR_DF_MODEL_ETC1S));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Pvrtc) == static_cast<uint32_t>(KHR_DF_MODEL_PVRTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Pvrtc2) == static_cast<uint32_t>(KHR_DF_MODEL_PVRTC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Uastc) == static_cast<uint32_t>(KHR_DF_MODEL_UASTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::Max) == static_cast<uint32_t>(KHR_DF_MODEL_MAX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Unspecified) == static_cast<uint32_t>(KHR_DF_TRANSFER_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Linear) == static_cast<uint32_t>(KHR_DF_TRANSFER_LINEAR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Srgb) == static_cast<uint32_t>(KHR_DF_TRANSFER_SRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SrgbEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SRGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Scrgb) == static_cast<uint32_t>(KHR_DF_TRANSFER_SCRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ScrgbEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SCRGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Itu) == static_cast<uint32_t>(KHR_DF_TRANSFER_ITU));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ItuOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ITU_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt601) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT601));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt601Oetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT601_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt709) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT709));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt709Oetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT709_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt2020) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT2020));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt2020Oetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT2020_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Smtpe170m) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Smtpe170mOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Smtpe170mEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Ntsc) == static_cast<uint32_t>(KHR_DF_TRANSFER_NTSC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::NtscEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_NTSC_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Slog) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SlogOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Slog2) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Slog2Oetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG2_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt1886) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT1886));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Bt1886Eotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT1886_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HlgOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HlgEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PqEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_PQ_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PqOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_PQ_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::DciP3) == static_cast<uint32_t>(KHR_DF_TRANSFER_DCIP3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::DciP3Eotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_DCIP3_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PalOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_PAL_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Pal625Eotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_PAL625_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::St240) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::St240Oetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::St240Eotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Acescc) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::AcesccOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCC_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Acescct) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCCT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::AcescctOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCCT_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::AdobeRgb) == static_cast<uint32_t>(KHR_DF_TRANSFER_ADOBERGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::AdobeRgbEotf) == static_cast<uint32_t>(KHR_DF_TRANSFER_ADOBERGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HlgUnnormalizedOetf) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_UNNORMALIZED_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::Max) == static_cast<uint32_t>(KHR_DF_TRANSFER_MAX));

    ris_ktx2::Ktx2Texture basis("test_files/test_basis_uastc.ktx2");
    REQUIRE(basis.IsValid());
    REQUIRE(basis.GetColorModel() == ris_ktx2::ColorModel::Uastc);
    const ris_ktx2::SupercompressionScheme scheme = basis.GetSupercompressionScheme();
    REQUIRE((scheme == ris_ktx2::SupercompressionScheme::None || scheme == ris_ktx2::SupercompressionScheme::Zstd));

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_SRGB;
    info.base_width = 4;
    info.base_height = 4;
    ris_ktx2::Ktx2Texture srgb(info);
    REQUIRE(srgb.GetSupercompressionScheme() == ris_ktx2::SupercompressionScheme::None);
    REQUIRE(srgb.GetColorModel() == ris_ktx2::ColorModel::RgbSda);
    REQUIRE(srgb.GetTransferFunction() == ris_ktx2::TransferFunction::Srgb);
    REQUIRE(srgb.GetPrimaries() == ris_ktx2::Primaries::Bt709);

    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Unspecified) == static_cast<uint32_t>(KHR_DF_PRIMARIES_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Bt709) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT709));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Srgb) == static_cast<uint32_t>(KHR_DF_PRIMARIES_SRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Bt601Ebu) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT601_EBU));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Bt601Smpte) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT601_SMPTE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Bt2020) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT2020));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Bt2100) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT2100));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::CieXyz) == static_cast<uint32_t>(KHR_DF_PRIMARIES_CIEXYZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Aces) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ACES));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Acescc) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ACESCC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Ntsc1953) == static_cast<uint32_t>(KHR_DF_PRIMARIES_NTSC1953));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Pal525) == static_cast<uint32_t>(KHR_DF_PRIMARIES_PAL525));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::DisplayP3) == static_cast<uint32_t>(KHR_DF_PRIMARIES_DISPLAYP3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::AdobeRgb) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ADOBERGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::Max) == static_cast<uint32_t>(KHR_DF_PRIMARIES_MAX));
}

TEST_CASE("cpp - KtxErrorCode values match KTX_error_code", "[cpp][KtxErrorCode]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::Success) == static_cast<uint32_t>(KTX_SUCCESS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileDataError) == static_cast<uint32_t>(KTX_FILE_DATA_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileIsPipe) == static_cast<uint32_t>(KTX_FILE_ISPIPE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileOpenFailed) == static_cast<uint32_t>(KTX_FILE_OPEN_FAILED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileOverflow) == static_cast<uint32_t>(KTX_FILE_OVERFLOW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileReadError) == static_cast<uint32_t>(KTX_FILE_READ_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileSeekError) == static_cast<uint32_t>(KTX_FILE_SEEK_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileUnexpectedEof) == static_cast<uint32_t>(KTX_FILE_UNEXPECTED_EOF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FileWriteError) == static_cast<uint32_t>(KTX_FILE_WRITE_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::GlError) == static_cast<uint32_t>(KTX_GL_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::InvalidOperation) == static_cast<uint32_t>(KTX_INVALID_OPERATION));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::InvalidValue) == static_cast<uint32_t>(KTX_INVALID_VALUE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::NotFound) == static_cast<uint32_t>(KTX_NOT_FOUND));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::OutOfMemory) == static_cast<uint32_t>(KTX_OUT_OF_MEMORY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::TranscodeFailed) == static_cast<uint32_t>(KTX_TRANSCODE_FAILED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UnknownFileFormat) == static_cast<uint32_t>(KTX_UNKNOWN_FILE_FORMAT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UnsupportedTextureType) == static_cast<uint32_t>(KTX_UNSUPPORTED_TEXTURE_TYPE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UnsupportedFeature) == static_cast<uint32_t>(KTX_UNSUPPORTED_FEATURE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::LibraryNotLinked) == static_cast<uint32_t>(KTX_LIBRARY_NOT_LINKED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::DecompressLengthError) == static_cast<uint32_t>(KTX_DECOMPRESS_LENGTH_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::DecompressChecksumError) == static_cast<uint32_t>(KTX_DECOMPRESS_CHECKSUM_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::ErrorMaxEnum) == static_cast<uint32_t>(KTX_ERROR_MAX_ENUM));
    REQUIRE(std::string(ris_ktx2::ErrorString(ris_ktx2::KtxErrorCode::FileOpenFailed)) == std::string(ris_ktxErrorString(KTX_FILE_OPEN_FAILED)));
}

TEST_CASE("cpp - RAII move semantics and reset", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 8;
    info.base_height = 4;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::AllocStorage);
    REQUIRE(tex.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.IsValid());
    REQUIRE(tex.IsValid());
    REQUIRE(tex.GetWidth() == 8);
    REQUIRE(tex.GetHeight() == 4);

    // Move construct
    ris_ktx2::Ktx2Texture moved(std::move(tex));
    REQUIRE_FALSE(tex.IsValid());
    REQUIRE(moved.IsValid());
    REQUIRE(moved.GetWidth() == 8);
    REQUIRE(moved.GetHeight() == 4);

    // Move assign
    ris_ktx2::Ktx2Texture assigned;
    assigned = std::move(moved);
    REQUIRE_FALSE(moved.IsValid());
    REQUIRE(assigned.IsValid());
    REQUIRE(assigned.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    assigned.Reset();
    REQUIRE_FALSE(assigned.IsValid());
}

TEST_CASE("cpp - constructors, setImageFromMemory, metadata, writeToMemory, memory constructor, and createCopy", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::AllocStorage);
    REQUIRE(tex.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.IsValid());

    std::vector<uint8_t> pixels(4 * 4 * 4, 0);
    for (size_t i = 0; i < pixels.size(); ++i)
    {
        pixels[i] = static_cast<uint8_t>((i * 7) & 0xFF);
    }
    REQUIRE(tex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.AddKVPairString("KTXwriter", "ris-ktx2-cpp-tests") == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.GetKVPairCount() >= 1);

    uint32_t valueLen = 0;
    void* value = nullptr;
    REQUIRE(tex.FindValue("KTXwriter", &valueLen, &value) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(std::strcmp(static_cast<const char*>(value), "ris-ktx2-cpp-tests") == 0);

    // Deep copy
    ris_ktx2::Ktx2Texture copy;
    REQUIRE(tex.CreateCopy(copy) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(copy.IsValid());
    REQUIRE(copy.GetWidth() == 4);
    REQUIRE(copy.GetHeight() == 4);
    REQUIRE(copy.GetDataSize() == tex.GetDataSize());
    REQUIRE(std::memcmp(copy.GetData(), tex.GetData(), tex.GetDataSize()) == 0);

    // Memory round-trip
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(tex.WriteToMemory(&bytes, &size) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(bytes != nullptr);
    REQUIRE(size > 0);

    ris_ktx2::Ktx2Texture loaded(bytes, size, ris_ktx2::TextureCreateFlags::LoadImageData);
    REQUIRE(loaded.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::Ktx2Texture::FreeMemory(bytes);

    REQUIRE(loaded.IsValid());
    REQUIRE(loaded.GetWidth() == 4);
    REQUIRE(loaded.GetHeight() == 4);
    REQUIRE(loaded.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);
    REQUIRE(std::memcmp(loaded.GetData(), pixels.data(), pixels.size()) == 0);

    REQUIRE(loaded.DeleteKVPair("KTXwriter") == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(loaded.FindValue("KTXwriter", &valueLen, &value) != ris_ktx2::KtxErrorCode::Success);
}

TEST_CASE("cpp - convertCompact produces 16-bit packed textures without mutating source", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 2;
    info.base_height = 1;

    ris_ktx2::Ktx2Texture src(info, ris_ktx2::TextureCreateStorage::AllocStorage);
    REQUIRE(src.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(src.IsValid());

    const std::vector<uint8_t> pixels = {
        0xFF, 0x00, 0x00, 0xFF,
        0x00, 0xFF, 0x00, 0x00,
    };
    REQUIRE(src.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);

    ris_ktx2::Ktx2Texture compact;
    REQUIRE(src.ConvertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16, compact) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(compact.IsValid());
    REQUIRE(compact.GetVkFormat() == VK_FORMAT_R5G6B5_UNORM_PACK16);
    REQUIRE(compact.GetElementSize() == 2);
    REQUIRE(compact.GetDataSize() == 4);
    REQUIRE(src.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    const uint8_t* data = compact.GetData();
    REQUIRE(data != nullptr);
    // Pixel 0: pure red -> 0xF800 (LE: 0x00, 0xF8)
    REQUIRE(data[0] == 0x00);
    REQUIRE(data[1] == 0xF8);
    // Pixel 1: pure green -> 0x07E0 (LE: 0xE0, 0x07)
    REQUIRE(data[2] == 0xE0);
    REQUIRE(data[3] == 0x07);
}

TEST_CASE("cpp - file constructor, Basis transcoding, errorString, and WGPU mapping", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture tex("test_files/test_basis_uastc.ktx2", ris_ktx2::TextureCreateFlags::LoadImageData);
    REQUIRE(tex.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.IsValid());
    REQUIRE(tex.NeedsTranscoding());

    REQUIRE(tex.TranscodeBasis(ris_ktx2::TranscodeFormat::RGBA32) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE_FALSE(tex.NeedsTranscoding());
    REQUIRE(tex.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    REQUIRE(ris_ktx2::GetWGPUTextureFormat(VK_FORMAT_R8_UNORM) == WGPUTextureFormat_R8Unorm);
    REQUIRE(ris_ktx2::GetWGPUTextureFormat(VK_FORMAT_R8G8_SNORM) == WGPUTextureFormat_RG8Snorm);
    REQUIRE(ris_ktx2::GetWGPUTextureFormat(VK_FORMAT_BC7_UNORM_BLOCK) == WGPUTextureFormat_BC7RGBAUnorm);
    REQUIRE(ris_ktx2::ErrorString(ris_ktx2::KtxErrorCode::Success) != nullptr);
}

TEST_CASE("cpp - ASTC compression and decoding", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 8;
    info.base_height = 8;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::AllocStorage);
    REQUIRE(tex.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.IsValid());

    std::vector<uint8_t> pixels(8 * 8 * 4, 128);
    REQUIRE(tex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);

    ris_ktx2::AstcParams params;
    params.block_dimension = ris_ktx2::AstcBlockDimension::D4x4;
    params.quality_level = ris_ktx2::AstcQualityLevel::Fastest;
    REQUIRE(tex.CompressAstcEx(params) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.IsCompressed());
    REQUIRE(tex.GetVkFormat() == VK_FORMAT_ASTC_4x4_UNORM_BLOCK);

    REQUIRE(tex.DecodeAstc() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE_FALSE(tex.IsCompressed());
    REQUIRE(tex.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);
}

TEST_CASE("cpp - constructors match the C# Ktx2Texture constructors", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture fromFile("test_files/test_basis_uastc.ktx2");
    REQUIRE(fromFile.IsValid());
    REQUIRE(fromFile.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(fromFile.NeedsTranscoding());

    ris_ktx2::Ktx2Texture missing("definitely_does_not_exist.ktx2");
    REQUIRE_FALSE(missing.IsValid());
    REQUIRE(missing.GetLastError() == ris_ktx2::KtxErrorCode::FileOpenFailed);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 2;
    ris_ktx2::Ktx2Texture created(info);
    REQUIRE(created.IsValid());
    REQUIRE(created.GetWidth() == 4);
    REQUIRE(created.GetHeight() == 2);

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(created.WriteToMemory(&bytes, &size) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::Ktx2Texture fromMemory(bytes, size);
    ris_ktx2::Ktx2Texture::FreeMemory(bytes);
    REQUIRE(fromMemory.IsValid());
    REQUIRE(fromMemory.GetVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    const uint8_t* noBytes = nullptr;
    ris_ktx2::Ktx2Texture empty(noBytes, 0);
    REQUIRE_FALSE(empty.IsValid());
    REQUIRE(empty.GetLastError() == ris_ktx2::KtxErrorCode::InvalidValue);
}

TEST_CASE("cpp - UastcFlags values match libktx ktx_pack_uastc_flag_bits_e", "[cpp][UastcFlags]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelFastest) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_FASTEST));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelFaster) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_FASTER));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelDefault) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_DEFAULT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelSlower) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_SLOWER));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelVerySlow) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_VERYSLOW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::MaxLevel) == static_cast<uint32_t>(KTX_PACK_UASTC_MAX_LEVEL));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LevelMask) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_MASK));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::FavorUastcError) == static_cast<uint32_t>(KTX_PACK_UASTC_FAVOR_UASTC_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::FavorBc7Error) == static_cast<uint32_t>(KTX_PACK_UASTC_FAVOR_BC7_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::Etc1FasterHints) == static_cast<uint32_t>(KTX_PACK_UASTC_ETC1_FASTER_HINTS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::Etc1FastestHints) == static_cast<uint32_t>(KTX_PACK_UASTC_ETC1_FASTEST_HINTS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::Etc1DisableFlipAndIndividual) == static_cast<uint32_t>(KTX_PACK_UASTC__ETC1_DISABLE_FLIP_AND_INDIVIDUAL));

    ris_ktx2::UastcFlags combined = ris_ktx2::UastcFlags::LevelFaster | ris_ktx2::UastcFlags::FavorBc7Error;
    REQUIRE((combined & ris_ktx2::UastcFlags::LevelMask) == ris_ktx2::UastcFlags::LevelFaster);
    REQUIRE((combined & ris_ktx2::UastcFlags::FavorBc7Error) == ris_ktx2::UastcFlags::FavorBc7Error);
    combined |= ris_ktx2::UastcFlags::Etc1FasterHints;
    REQUIRE((combined & ris_ktx2::UastcFlags::Etc1FasterHints) == ris_ktx2::UastcFlags::Etc1FasterHints);
}

TEST_CASE("cpp - BasisParams default constructor matches ris_ktxBasisParams_InitDefaults and compressBasisEx works", "[cpp][BasisParams]")
{
    const ris_ktxBasisParams cDefaults = ris_ktxBasisParams_InitDefaults();
    const ris_ktx2::BasisParams cppDefaults;
    REQUIRE(cppDefaults.compression_level == cDefaults.compressionLevel);
    REQUIRE(cppDefaults.quality_level == cDefaults.qualityLevel);
    REQUIRE(cppDefaults.normal_map == (cDefaults.normalMap != 0));
    REQUIRE(cppDefaults.thread_count == cDefaults.threadCount);
    REQUIRE(cppDefaults.uastc == (cDefaults.uastc != 0));
    REQUIRE(static_cast<uint32_t>(cppDefaults.uastc_flags) == static_cast<uint32_t>(cDefaults.uastcFlags));
    REQUIRE(cppDefaults.uastc_rdo == (cDefaults.uastcRDO != 0));
    REQUIRE(cppDefaults.uastc_rdo_quality_scalar == cDefaults.uastcRDOQualityScalar);
    REQUIRE(cppDefaults.verbose == (cDefaults.verbose != 0));
    for (int i = 0; i < 4; ++i) REQUIRE(cppDefaults.input_swizzle[i] == cDefaults.inputSwizzle[i]);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;
    std::vector<uint8_t> pixels(4 * 4 * 4, 200);

    ris_ktx2::Ktx2Texture etc1sTex(info);
    REQUIRE(etc1sTex.IsValid());
    REQUIRE(etc1sTex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::BasisParams etc1sParams;
    etc1sParams.compression_level = 2;
    etc1sParams.quality_level = 128;
    etc1sParams.thread_count = 1;
    REQUIRE(etc1sTex.CompressBasisEx(etc1sParams) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(etc1sTex.NeedsTranscoding());
    REQUIRE(etc1sTex.GetColorModel() == ris_ktx2::ColorModel::Etc1s);

    ris_ktx2::Ktx2Texture uastcTex(info);
    REQUIRE(uastcTex.IsValid());
    REQUIRE(uastcTex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::BasisParams uastcParams;
    uastcParams.uastc = true;
    uastcParams.uastc_flags = ris_ktx2::UastcFlags::LevelFastest | ris_ktx2::UastcFlags::FavorUastcError;
    uastcParams.thread_count = 1;
    REQUIRE(uastcTex.CompressBasisEx(uastcParams) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(uastcTex.NeedsTranscoding());
    REQUIRE(uastcTex.GetColorModel() == ris_ktx2::ColorModel::Uastc);
}

TEST_CASE("cpp - setTransferFunction and setPrimaries round-trip with getters", "[cpp][dfd]")
{
    ris_ktx2::Ktx2Texture empty;
    REQUIRE(empty.SetTransferFunction(ris_ktx2::TransferFunction::Linear) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(empty.SetPrimaries(ris_ktx2::Primaries::Bt709) == ris_ktx2::KtxErrorCode::InvalidValue);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;

    ris_ktx2::Ktx2Texture tex(info);
    REQUIRE(tex.IsValid());

    // libktx forbids setting SRGB transfer on a non-SRGB VkFormat
    REQUIRE(tex.SetTransferFunction(ris_ktx2::TransferFunction::Srgb) == ris_ktx2::KtxErrorCode::InvalidOperation);

    REQUIRE(tex.SetTransferFunction(ris_ktx2::TransferFunction::Itu) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.GetTransferFunction() == ris_ktx2::TransferFunction::Itu);

    REQUIRE(tex.SetTransferFunction(ris_ktx2::TransferFunction::Linear) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.GetTransferFunction() == ris_ktx2::TransferFunction::Linear);

    REQUIRE(tex.SetPrimaries(ris_ktx2::Primaries::DisplayP3) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.GetPrimaries() == ris_ktx2::Primaries::DisplayP3);

    REQUIRE(tex.SetPrimaries(ris_ktx2::Primaries::Bt709) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.GetPrimaries() == ris_ktx2::Primaries::Bt709);
}

TEST_CASE("cpp - extended AstcParams and BasisParams defaults and compression", "[cpp][AstcParams][BasisParams]")
{
    const ris_ktxAstcParams cAstc = ris_ktxAstcParams_InitDefaults();
    const ris_ktx2::AstcParams cppAstc;
    REQUIRE(cppAstc.perceptual == (cAstc.perceptual != 0));

    const ris_ktxBasisParams cBasis = ris_ktxBasisParams_InitDefaults();
    const ris_ktx2::BasisParams cppBasis;
    REQUIRE(cppBasis.max_endpoints == cBasis.maxEndpoints);
    REQUIRE(cppBasis.endpoint_rdo_threshold == cBasis.endpointRDOThreshold);
    REQUIRE(cppBasis.max_selectors == cBasis.maxSelectors);
    REQUIRE(cppBasis.selector_rdo_threshold == cBasis.selectorRDOThreshold);
    REQUIRE(cppBasis.no_endpoint_rdo == (cBasis.noEndpointRDO != 0));
    REQUIRE(cppBasis.no_selector_rdo == (cBasis.noSelectorRDO != 0));
    REQUIRE(cppBasis.separate_rg_to_rgb_a == (cBasis.separateRGToRGB_A != 0));
    REQUIRE(cppBasis.pre_swizzle == (cBasis.preSwizzle != 0));
    REQUIRE(cppBasis.uastc_rdo_dict_size == cBasis.uastcRDODictSize);
    REQUIRE(cppBasis.uastc_rdo_max_smooth_block_error_scale == cBasis.uastcRDOMaxSmoothBlockErrorScale);
    REQUIRE(cppBasis.uastc_rdo_max_smooth_block_std_dev == cBasis.uastcRDOMaxSmoothBlockStdDev);
    REQUIRE(cppBasis.uastc_rdo_dont_favor_simpler_modes == (cBasis.uastcRDODontFavorSimplerModes != 0));
    REQUIRE(cppBasis.uastc_rdo_no_multithreading == (cBasis.uastcRDONoMultithreading != 0));

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 8;
    info.base_height = 8;
    std::vector<uint8_t> pixels(8 * 8 * 4, 160);

    // ASTC perceptual
    ris_ktx2::Ktx2Texture astcTex(info);
    REQUIRE(astcTex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::AstcParams astcParams;
    astcParams.mode = ris_ktx2::AstcEncoderMode::Ldr;
    astcParams.perceptual = true;
    astcParams.thread_count = 1;
    REQUIRE(astcTex.CompressAstcEx(astcParams) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(astcTex.GetColorModel() == ris_ktx2::ColorModel::Astc);

    // ETC1S tuning
    ris_ktx2::Ktx2Texture etc1sTex(info);
    REQUIRE(etc1sTex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::BasisParams etc1sParams;
    etc1sParams.compression_level = 2;
    etc1sParams.max_endpoints = 64;
    etc1sParams.max_selectors = 64;
    etc1sParams.endpoint_rdo_threshold = 1.5f;
    etc1sParams.selector_rdo_threshold = 1.75f;
    etc1sParams.no_endpoint_rdo = true;
    etc1sParams.no_selector_rdo = true;
    etc1sParams.separate_rg_to_rgb_a = true;
    etc1sParams.thread_count = 1;
    REQUIRE(etc1sTex.CompressBasisEx(etc1sParams) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(etc1sTex.GetColorModel() == ris_ktx2::ColorModel::Etc1s);

    // UASTC RDO tuning + preSwizzle
    ris_ktx2::Ktx2Texture uastcTex(info);
    REQUIRE(uastcTex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(uastcTex.AddKVPairString("KTXswizzle", "rgba") == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::BasisParams uastcParams;
    uastcParams.uastc = true;
    uastcParams.uastc_flags = ris_ktx2::UastcFlags::LevelFastest;
    uastcParams.pre_swizzle = true;
    uastcParams.uastc_rdo = true;
    uastcParams.uastc_rdo_quality_scalar = 1.5f;
    uastcParams.uastc_rdo_dict_size = 1024;
    uastcParams.uastc_rdo_max_smooth_block_error_scale = 10.0f;
    uastcParams.uastc_rdo_max_smooth_block_std_dev = 18.0f;
    uastcParams.uastc_rdo_dont_favor_simpler_modes = true;
    uastcParams.uastc_rdo_no_multithreading = true;
    uastcParams.thread_count = 1;
    REQUIRE(uastcTex.CompressBasisEx(uastcParams) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(uastcTex.GetColorModel() == ris_ktx2::ColorModel::Uastc);
}

TEST_CASE("cpp - deferred loadImageData, loadDeflatedImageData, and getDataSizeUncompressed", "[cpp][deferred]")
{
    ris_ktx2::Ktx2Texture empty;
    REQUIRE(empty.GetDataSizeUncompressed() == 0);
    REQUIRE(empty.LoadImageData() == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(empty.LoadDeflatedImageData() == ris_ktx2::KtxErrorCode::InvalidValue);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 8;
    info.base_height = 8;

    std::vector<uint8_t> pixels(8 * 8 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 29 + 11) & 0xFF);

    ris_ktx2::Ktx2Texture src(info);
    REQUIRE(src.IsValid());
    REQUIRE(src.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(src.DeflateZstd(3) == ris_ktx2::KtxErrorCode::Success);

    uint8_t* rawBytes = nullptr;
    size_t rawSize = 0;
    REQUIRE(src.WriteToMemory(&rawBytes, &rawSize) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(rawBytes != nullptr);

    // Deferred load into internal storage
    ris_ktx2::Ktx2Texture deferred(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NoFlags);
    REQUIRE(deferred.IsValid());
    REQUIRE(deferred.GetWidth() == 8);
    REQUIRE(deferred.GetHeight() == 8);
    REQUIRE(deferred.GetSupercompressionScheme() == ris_ktx2::SupercompressionScheme::Zstd);
    REQUIRE(deferred.GetPData() == nullptr);
    REQUIRE(deferred.GetDataSizeUncompressed() == pixels.size());

    REQUIRE(deferred.LoadImageData() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(deferred.GetPData() != nullptr);
    REQUIRE(deferred.GetDataSize() == pixels.size());
    REQUIRE(std::memcmp(deferred.GetData(), pixels.data(), pixels.size()) == 0);

    // Deferred load into caller-provided buffer
    ris_ktx2::Ktx2Texture deferredBufTex(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NoFlags);
    REQUIRE(deferredBufTex.IsValid());
    std::vector<uint8_t> outBuf(deferredBufTex.GetDataSizeUncompressed(), 0);
    REQUIRE(deferredBufTex.LoadImageData(outBuf.data(), outBuf.size()) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(outBuf == pixels);

    // Deferred loadDeflatedImageData into internal storage
    ris_ktx2::Ktx2Texture deflatedTex(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NoFlags);
    REQUIRE(deflatedTex.IsValid());
    REQUIRE(deflatedTex.LoadDeflatedImageData() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(deflatedTex.GetPData() != nullptr);
    REQUIRE(deflatedTex.GetDataSize() > 0);

    ris_ktx2::Ktx2Texture::FreeMemory(rawBytes);
}

TEST_CASE("cpp - SetImageFromStdioStream, WriteToStdioStream and stdio stream constructor round trip",
          "[cpp][stream]")
{
    std::vector<uint8_t> pixels(4 * 4 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 17 + 9) & 0xFF);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;
    ris_ktx2::Ktx2Texture texture(info);
    REQUIRE(texture.IsValid());

    FILE* src = std::tmpfile();
    REQUIRE(src != nullptr);
    REQUIRE(std::fwrite(pixels.data(), 1, pixels.size(), src) == pixels.size());
    std::rewind(src);
    REQUIRE(texture.SetImageFromStdioStream(0, 0, 0, src, pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(std::memcmp(texture.GetData(), pixels.data(), pixels.size()) == 0);
    std::fclose(src);

    FILE* dst = std::tmpfile();
    REQUIRE(dst != nullptr);
    REQUIRE(texture.WriteToStdioStream(dst) == ris_ktx2::KtxErrorCode::Success);
    std::rewind(dst);

    ris_ktx2::Ktx2Texture loaded(dst);
    REQUIRE(loaded.IsValid());
    REQUIRE(loaded.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(loaded.GetWidth() == 4);
    REQUIRE(loaded.GetHeight() == 4);
    REQUIRE(loaded.GetDataSize() == pixels.size());
    REQUIRE(std::memcmp(loaded.GetData(), pixels.data(), pixels.size()) == 0);
    std::fclose(dst);

    // Null-argument handling.
    ris_ktx2::Ktx2Texture null_stdio(static_cast<FILE*>(nullptr));
    REQUIRE_FALSE(null_stdio.IsValid());
    REQUIRE(null_stdio.GetLastError() == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(texture.SetImageFromStdioStream(0, 0, 0, nullptr, pixels.size()) ==
            ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(texture.WriteToStdioStream(nullptr) == ris_ktx2::KtxErrorCode::InvalidValue);

    ris_ktx2::Ktx2Texture empty;
    FILE* tmp = std::tmpfile();
    REQUIRE(tmp != nullptr);
    REQUIRE(empty.SetImageFromStdioStream(0, 0, 0, tmp, pixels.size()) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(empty.WriteToStdioStream(tmp) == ris_ktx2::KtxErrorCode::InvalidValue);
    std::fclose(tmp);
}

// Minimal custom ktxStream backed by a growable in-memory buffer.
struct CppMemoryKtxStream
{
    ktxStream stream;
    std::vector<uint8_t> bytes;
    size_t pos = 0;
};

static CppMemoryKtxStream* CppSelf(ktxStream* str)
{
    return static_cast<CppMemoryKtxStream*>(str->data.custom_ptr.address);
}

static KTX_error_code CppStreamRead(ktxStream* str, void* dst, const ktx_size_t count)
{
    CppMemoryKtxStream* self = CppSelf(str);
    if (self->pos + count > self->bytes.size()) return KTX_FILE_UNEXPECTED_EOF;
    std::memcpy(dst, self->bytes.data() + self->pos, count);
    self->pos += count;
    return KTX_SUCCESS;
}

static KTX_error_code CppStreamSkip(ktxStream* str, const ktx_size_t count)
{
    CppMemoryKtxStream* self = CppSelf(str);
    if (self->pos + count > self->bytes.size()) return KTX_FILE_UNEXPECTED_EOF;
    self->pos += count;
    return KTX_SUCCESS;
}

static KTX_error_code CppStreamWrite(ktxStream* str, const void* src, const ktx_size_t size,
                                     const ktx_size_t count)
{
    CppMemoryKtxStream* self = CppSelf(str);
    const size_t total = size * count;
    if (self->pos + total > self->bytes.size()) self->bytes.resize(self->pos + total);
    std::memcpy(self->bytes.data() + self->pos, src, total);
    self->pos += total;
    return KTX_SUCCESS;
}

static KTX_error_code CppStreamGetPos(ktxStream* str, ktx_off_t* const offset)
{
    *offset = static_cast<ktx_off_t>(CppSelf(str)->pos);
    return KTX_SUCCESS;
}

static KTX_error_code CppStreamSetPos(ktxStream* str, const ktx_off_t offset)
{
    CppMemoryKtxStream* self = CppSelf(str);
    if (offset < 0 || static_cast<size_t>(offset) > self->bytes.size()) return KTX_INVALID_OPERATION;
    self->pos = static_cast<size_t>(offset);
    return KTX_SUCCESS;
}

static KTX_error_code CppStreamGetSize(ktxStream* str, ktx_size_t* const size)
{
    *size = CppSelf(str)->bytes.size();
    return KTX_SUCCESS;
}

static void CppStreamDestruct(ktxStream* str) { (void)str; }

static void InitCppMemoryStream(CppMemoryKtxStream& mem)
{
    mem.pos = 0;
    std::memset(&mem.stream, 0, sizeof(mem.stream));
    mem.stream.read = CppStreamRead;
    mem.stream.skip = CppStreamSkip;
    mem.stream.write = CppStreamWrite;
    mem.stream.getpos = CppStreamGetPos;
    mem.stream.setpos = CppStreamSetPos;
    mem.stream.getsize = CppStreamGetSize;
    mem.stream.destruct = CppStreamDestruct;
    mem.stream.type = eStreamTypeCustom;
    // libktx asserts that the stream data pointer is non-null; point it at the owner.
    mem.stream.data.custom_ptr.address = &mem;
}

TEST_CASE("cpp - WriteToStream and ktxStream constructor round trip through a custom ktxStream",
          "[cpp][stream]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;
    ris_ktx2::Ktx2Texture texture(info);
    REQUIRE(texture.IsValid());

    std::vector<uint8_t> pixels(4 * 4 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 23 + 1) & 0xFF);
    REQUIRE(texture.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);

    CppMemoryKtxStream mem;
    InitCppMemoryStream(mem);
    REQUIRE(texture.WriteToStream(&mem.stream) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(mem.bytes.size() > 0);

    uint8_t* ktx_bytes = nullptr;
    size_t ktx_size = 0;
    REQUIRE(texture.WriteToMemory(&ktx_bytes, &ktx_size) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(mem.bytes.size() == ktx_size);
    REQUIRE(std::memcmp(mem.bytes.data(), ktx_bytes, ktx_size) == 0);
    ris_ktx2::Ktx2Texture::FreeMemory(ktx_bytes);

    mem.pos = 0;
    ris_ktx2::Ktx2Texture loaded(&mem.stream);
    REQUIRE(loaded.IsValid());
    REQUIRE(loaded.GetLastError() == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(loaded.GetWidth() == 4);
    REQUIRE(loaded.GetDataSize() == pixels.size());
    REQUIRE(std::memcmp(loaded.GetData(), pixels.data(), pixels.size()) == 0);

    // Null-argument handling.
    ris_ktx2::Ktx2Texture null_stream(static_cast<ktxStream*>(nullptr));
    REQUIRE_FALSE(null_stream.IsValid());
    REQUIRE(null_stream.GetLastError() == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(texture.WriteToStream(nullptr) == ris_ktx2::KtxErrorCode::InvalidValue);

    ris_ktx2::Ktx2Texture empty;
    REQUIRE(empty.WriteToStream(&mem.stream) == ris_ktx2::KtxErrorCode::InvalidValue);

    // Existing constructors are unaffected by the new overloads.
    ris_ktx2::Ktx2Texture from_memory(mem.bytes.data(), mem.bytes.size());
    REQUIRE(from_memory.IsValid());
    ris_ktx2::Ktx2Texture missing_file("does-not-exist.ktx2");
    REQUIRE_FALSE(missing_file.IsValid());
}

#include <catch2/catch_test_macros.hpp>
#include <ris-ktx2/ris_ktx2.hpp>
#include <ris-ktx2/WGPU.hpp>
#include <ris-ktx2/Vulkan.hpp>
#include <ris_ktxTextureCreateInfo.hpp>
#include <ris_ktxAstcParams.hpp>
#include <ris_ktx.hpp>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("cpp - default constructed Ktx2Texture is empty and safe to query", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture tex;
    REQUIRE_FALSE(tex.isValid());
    REQUIRE_FALSE(static_cast<bool>(tex));
    REQUIRE(tex.getWidth() == 0);
    REQUIRE(tex.getHeight() == 0);
    REQUIRE(tex.getDepth() == 0);
    REQUIRE(tex.getNumDimensions() == 0);
    REQUIRE(tex.getNumLevels() == 0);
    REQUIRE(tex.getNumLayers() == 0);
    REQUIRE(tex.getNumFaces() == 0);
    REQUIRE(tex.getDataSize() == 0);
    REQUIRE(tex.getData() == nullptr);
    REQUIRE(tex.getPData() == nullptr);
    REQUIRE(tex.getVkFormat() == VK_FORMAT_UNDEFINED);
    REQUIRE_FALSE(tex.isCompressed());
    REQUIRE_FALSE(tex.isArray());
    REQUIRE_FALSE(tex.isCubemap());
    REQUIRE_FALSE(tex.needsTranscoding());
    REQUIRE(tex.getSupercompressionScheme() == ris_ktx2::SupercompressionScheme::NONE);
    REQUIRE(tex.getKVPairCount() == 0);
    REQUIRE(tex.getDfd() == nullptr);
    REQUIRE(tex.getDfdSize() == 0);

    size_t offset = 0;
    REQUIRE(tex.getImageOffset(0, 0, 0, &offset) == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    ris_ktx2::Ktx2Texture copy;
    REQUIRE(tex.createCopy(copy) == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    REQUIRE(tex.convertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16, copy) == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    REQUIRE(tex.writeToNamedFile("should_not_exist.ktx2") == ris_ktx2::KtxErrorCode::INVALID_VALUE);
}

TEST_CASE("cpp - TextureCreateInfo default constructor matches InitDefaults", "[cpp][TextureCreateInfo]")
{
    ris_ktx2::TextureCreateInfo info;
    const ris_ktxTextureCreateInfo c = ris_ktxTextureCreateInfo_InitDefaults();
    REQUIRE(info.vkFormat == VK_FORMAT_UNDEFINED);
    REQUIRE(static_cast<uint32_t>(info.vkFormat) == c.vkFormat);
    REQUIRE(info.baseWidth == 0);
    REQUIRE(info.baseHeight == 0);
    REQUIRE(info.baseDepth == 1);
    REQUIRE(info.numDimensions == 2);
    REQUIRE(info.numLevels == 1);
    REQUIRE(info.numLayers == 1);
    REQUIRE(info.numFaces == 1);
    REQUIRE(info.isArray == false);
    REQUIRE(info.generateMipmaps == false);
    REQUIRE(info.baseDepth == c.baseDepth);
    REQUIRE(info.numDimensions == c.numDimensions);
    REQUIRE(info.numLevels == c.numLevels);
    REQUIRE(info.numLayers == c.numLayers);
    REQUIRE(info.numFaces == c.numFaces);
}

TEST_CASE("cpp - TextureCreateFlags values match libktx and combine", "[cpp][TextureCreateFlags]")
{
    using ris_ktx2::TextureCreateFlags;
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::NO_FLAGS) == KTX_TEXTURE_CREATE_NO_FLAGS);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::LOAD_IMAGE_DATA) == KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::RAW_KV_DATA) == KTX_TEXTURE_CREATE_RAW_KVDATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::SKIP_KV_DATA) == KTX_TEXTURE_CREATE_SKIP_KVDATA_BIT);
    REQUIRE(static_cast<uint32_t>(TextureCreateFlags::CHECK_GLTF_BASISU) == KTX_TEXTURE_CREATE_CHECK_GLTF_BASISU_BIT);

    TextureCreateFlags flags = TextureCreateFlags::LOAD_IMAGE_DATA | TextureCreateFlags::SKIP_KV_DATA;
    REQUIRE(static_cast<uint32_t>(flags) == 0x05u);
    REQUIRE((flags & TextureCreateFlags::SKIP_KV_DATA) == TextureCreateFlags::SKIP_KV_DATA);
    REQUIRE((flags & TextureCreateFlags::RAW_KV_DATA) == TextureCreateFlags::NO_FLAGS);
    flags |= TextureCreateFlags::CHECK_GLTF_BASISU;
    REQUIRE(static_cast<uint32_t>(flags) == 0x0Du);

    REQUIRE(static_cast<uint32_t>(ris_ktx2::TextureCreateStorage::NO_STORAGE) == KTX_TEXTURE_CREATE_NO_STORAGE);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TextureCreateStorage::ALLOC_STORAGE) == KTX_TEXTURE_CREATE_ALLOC_STORAGE);

    ris_ktx2::Ktx2Texture tex("test_files/test_basis_uastc.ktx2", TextureCreateFlags::LOAD_IMAGE_DATA | TextureCreateFlags::SKIP_KV_DATA);
    REQUIRE(tex.isValid());
}

TEST_CASE("cpp - AstcParams default constructor matches InitDefaults", "[cpp][AstcParams]")
{
    ris_ktx2::AstcParams p;
    const ris_ktxAstcParams c = ris_ktxAstcParams_InitDefaults();
    REQUIRE(p.qualityLevel == c.qualityLevel);
    REQUIRE(p.verbose == (c.verbose != 0));
    REQUIRE(p.blockDimension == c.blockDimension);
    REQUIRE(std::memcmp(p.inputSwizzle, c.inputSwizzle, 4) == 0);
    REQUIRE(static_cast<uint32_t>(p.mode) == static_cast<uint32_t>(c.mode));
    REQUIRE(p.normalMap == (c.normalMap != 0));
    REQUIRE(p.threadCount == c.threadCount);
    REQUIRE(p.qualityLevel == KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST);
    REQUIRE(p.blockDimension == KTX_PACK_ASTC_BLOCK_DIMENSION_4x4);
    REQUIRE(p.mode == ris_ktx2::AstcEncoderMode::DEFAULT);
}

TEST_CASE("cpp - AstcEncoderMode values match ktx_pack_astc_encoder_mode_e", "[cpp][AstcParams][AstcEncoderMode]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::DEFAULT) == KTX_PACK_ASTC_ENCODER_MODE_DEFAULT);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::LDR) == KTX_PACK_ASTC_ENCODER_MODE_LDR);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::HDR) == KTX_PACK_ASTC_ENCODER_MODE_HDR);
    REQUIRE(static_cast<uint32_t>(ris_ktx2::AstcEncoderMode::MAX) == KTX_PACK_ASTC_ENCODER_MODE_MAX);
}

TEST_CASE("cpp - TranscodeFlags and TranscodeFormat values match libktx", "[cpp][Transcode]")
{
    using ris_ktx2::TranscodeFlags;
    using ris_ktx2::TranscodeFormat;
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::NONE) == 0u);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::PVRTC_DECODE_TO_NEXT_POW2) == KTX_TF_PVRTC_DECODE_TO_NEXT_POW2);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS) == KTX_TF_TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS);
    REQUIRE(static_cast<uint32_t>(TranscodeFlags::HIGH_QUALITY) == KTX_TF_HIGH_QUALITY);
    TranscodeFlags f = TranscodeFlags::HIGH_QUALITY | TranscodeFlags::PVRTC_DECODE_TO_NEXT_POW2;
    REQUIRE(static_cast<uint32_t>(f) == 34u);
    REQUIRE((f & TranscodeFlags::HIGH_QUALITY) == TranscodeFlags::HIGH_QUALITY);
    REQUIRE((f & TranscodeFlags::TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS) == TranscodeFlags::NONE);
    f |= TranscodeFlags::TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS;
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
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::ASTC_4X4_RGBA) == KTX_TTF_ASTC_4x4_RGBA);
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
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::NO_SELECTION) == KTX_TTF_NOSELECTION);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC7_M6_RGB) == KTX_TTF_BC7_M6_RGB);
    REQUIRE(static_cast<uint32_t>(TranscodeFormat::BC7_M5_RGBA) == KTX_TTF_BC7_M5_RGBA);
}

TEST_CASE("cpp - SupercompressionScheme, ColorModel, TransferFunction and Primaries values match libktx", "[cpp][Enums]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::NONE) == static_cast<uint32_t>(KTX_SS_NONE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BASIS_LZ) == static_cast<uint32_t>(KTX_SS_BASIS_LZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::ZSTD) == static_cast<uint32_t>(KTX_SS_ZSTD));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::ZLIB) == static_cast<uint32_t>(KTX_SS_ZLIB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BEGIN_RANGE) == static_cast<uint32_t>(KTX_SS_BEGIN_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::END_RANGE) == static_cast<uint32_t>(KTX_SS_END_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BEGIN_VENDOR_RANGE) == static_cast<uint32_t>(KTX_SS_BEGIN_VENDOR_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::END_VENDOR_RANGE) == static_cast<uint32_t>(KTX_SS_END_VENDOR_RANGE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::SupercompressionScheme::BEGIN_RESERVED) == static_cast<uint32_t>(KTX_SS_BEGIN_RESERVED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::UNSPECIFIED) == static_cast<uint32_t>(KHR_DF_MODEL_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::RGB_SDA) == static_cast<uint32_t>(KHR_DF_MODEL_RGBSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YUV_SDA) == static_cast<uint32_t>(KHR_DF_MODEL_YUVSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YIQ_SDA) == static_cast<uint32_t>(KHR_DF_MODEL_YIQSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::LAB_SDA) == static_cast<uint32_t>(KHR_DF_MODEL_LABSDA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::CMYKA) == static_cast<uint32_t>(KHR_DF_MODEL_CMYKA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::XYZW) == static_cast<uint32_t>(KHR_DF_MODEL_XYZW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HSVA_ANG) == static_cast<uint32_t>(KHR_DF_MODEL_HSVA_ANG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HSLA_ANG) == static_cast<uint32_t>(KHR_DF_MODEL_HSLA_ANG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HSVA_HEX) == static_cast<uint32_t>(KHR_DF_MODEL_HSVA_HEX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::HSLA_HEX) == static_cast<uint32_t>(KHR_DF_MODEL_HSLA_HEX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YCGCOA) == static_cast<uint32_t>(KHR_DF_MODEL_YCGCOA));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::YCCBCCRC) == static_cast<uint32_t>(KHR_DF_MODEL_YCCBCCRC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ICTCP) == static_cast<uint32_t>(KHR_DF_MODEL_ICTCP));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::CIE_XYZ) == static_cast<uint32_t>(KHR_DF_MODEL_CIEXYZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::CIE_XYY) == static_cast<uint32_t>(KHR_DF_MODEL_CIEXYY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT1A) == static_cast<uint32_t>(KHR_DF_MODEL_DXT1A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC1A) == static_cast<uint32_t>(KHR_DF_MODEL_BC1A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT2) == static_cast<uint32_t>(KHR_DF_MODEL_DXT2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT3) == static_cast<uint32_t>(KHR_DF_MODEL_DXT3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC2) == static_cast<uint32_t>(KHR_DF_MODEL_BC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT4) == static_cast<uint32_t>(KHR_DF_MODEL_DXT4));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT5) == static_cast<uint32_t>(KHR_DF_MODEL_DXT5));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC3) == static_cast<uint32_t>(KHR_DF_MODEL_BC3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ATI1N) == static_cast<uint32_t>(KHR_DF_MODEL_ATI1N));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXT5A) == static_cast<uint32_t>(KHR_DF_MODEL_DXT5A));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC4) == static_cast<uint32_t>(KHR_DF_MODEL_BC4));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ATI2N_XY) == static_cast<uint32_t>(KHR_DF_MODEL_ATI2N_XY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::DXN) == static_cast<uint32_t>(KHR_DF_MODEL_DXN));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC5) == static_cast<uint32_t>(KHR_DF_MODEL_BC5));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC6H) == static_cast<uint32_t>(KHR_DF_MODEL_BC6H));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::BC7) == static_cast<uint32_t>(KHR_DF_MODEL_BC7));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ETC1) == static_cast<uint32_t>(KHR_DF_MODEL_ETC1));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ETC2) == static_cast<uint32_t>(KHR_DF_MODEL_ETC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ASTC) == static_cast<uint32_t>(KHR_DF_MODEL_ASTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::ETC1S) == static_cast<uint32_t>(KHR_DF_MODEL_ETC1S));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::PVRTC) == static_cast<uint32_t>(KHR_DF_MODEL_PVRTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::PVRTC2) == static_cast<uint32_t>(KHR_DF_MODEL_PVRTC2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::UASTC) == static_cast<uint32_t>(KHR_DF_MODEL_UASTC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::ColorModel::MAX) == static_cast<uint32_t>(KHR_DF_MODEL_MAX));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::UNSPECIFIED) == static_cast<uint32_t>(KHR_DF_TRANSFER_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::LINEAR) == static_cast<uint32_t>(KHR_DF_TRANSFER_LINEAR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SRGB) == static_cast<uint32_t>(KHR_DF_TRANSFER_SRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SRGB_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SRGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SCRGB) == static_cast<uint32_t>(KHR_DF_TRANSFER_SCRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SCRGB_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SCRGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ITU) == static_cast<uint32_t>(KHR_DF_TRANSFER_ITU));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ITU_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ITU_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT601) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT601));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT601_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT601_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT709) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT709));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT709_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT709_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT2020) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT2020));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT2020_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT2020_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SMTPE170M) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SMTPE170M_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SMTPE170M_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SMTPE170M_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::NTSC) == static_cast<uint32_t>(KHR_DF_TRANSFER_NTSC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::NTSC_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_NTSC_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SLOG) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SLOG_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SLOG2) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG2));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::SLOG2_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_SLOG2_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT1886) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT1886));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::BT1886_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_BT1886_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HLG_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HLG_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PQ_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_PQ_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PQ_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_PQ_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::DCI_P3) == static_cast<uint32_t>(KHR_DF_TRANSFER_DCIP3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::DCI_P3_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_DCIP3_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PAL_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_PAL_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::PAL625_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_PAL625_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ST240) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ST240_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ST240_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ST240_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ACESCC) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ACESCC_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCC_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ACESCCT) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCCT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ACESCCT_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ACESCCT_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ADOBE_RGB) == static_cast<uint32_t>(KHR_DF_TRANSFER_ADOBERGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::ADOBE_RGB_EOTF) == static_cast<uint32_t>(KHR_DF_TRANSFER_ADOBERGB_EOTF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::HLG_UNNORMALIZED_OETF) == static_cast<uint32_t>(KHR_DF_TRANSFER_HLG_UNNORMALIZED_OETF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::TransferFunction::MAX) == static_cast<uint32_t>(KHR_DF_TRANSFER_MAX));

    ris_ktx2::Ktx2Texture basis("test_files/test_basis_uastc.ktx2");
    REQUIRE(basis.isValid());
    REQUIRE(basis.getColorModel() == ris_ktx2::ColorModel::UASTC);
    const ris_ktx2::SupercompressionScheme scheme = basis.getSupercompressionScheme();
    REQUIRE((scheme == ris_ktx2::SupercompressionScheme::NONE || scheme == ris_ktx2::SupercompressionScheme::ZSTD));

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_SRGB;
    info.baseWidth = 4;
    info.baseHeight = 4;
    ris_ktx2::Ktx2Texture srgb(info);
    REQUIRE(srgb.getSupercompressionScheme() == ris_ktx2::SupercompressionScheme::NONE);
    REQUIRE(srgb.getColorModel() == ris_ktx2::ColorModel::RGB_SDA);
    REQUIRE(srgb.getTransferFunction() == ris_ktx2::TransferFunction::SRGB);
    REQUIRE(srgb.getPrimaries() == ris_ktx2::Primaries::BT709);

    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::UNSPECIFIED) == static_cast<uint32_t>(KHR_DF_PRIMARIES_UNSPECIFIED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::BT709) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT709));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::SRGB) == static_cast<uint32_t>(KHR_DF_PRIMARIES_SRGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::BT601_EBU) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT601_EBU));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::BT601_SMPTE) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT601_SMPTE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::BT2020) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT2020));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::BT2100) == static_cast<uint32_t>(KHR_DF_PRIMARIES_BT2100));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::CIE_XYZ) == static_cast<uint32_t>(KHR_DF_PRIMARIES_CIEXYZ));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::ACES) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ACES));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::ACESCC) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ACESCC));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::NTSC1953) == static_cast<uint32_t>(KHR_DF_PRIMARIES_NTSC1953));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::PAL525) == static_cast<uint32_t>(KHR_DF_PRIMARIES_PAL525));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::DISPLAY_P3) == static_cast<uint32_t>(KHR_DF_PRIMARIES_DISPLAYP3));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::ADOBE_RGB) == static_cast<uint32_t>(KHR_DF_PRIMARIES_ADOBERGB));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::Primaries::MAX) == static_cast<uint32_t>(KHR_DF_PRIMARIES_MAX));
}

TEST_CASE("cpp - KtxErrorCode values match KTX_error_code", "[cpp][KtxErrorCode]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::SUCCESS) == static_cast<uint32_t>(KTX_SUCCESS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_DATA_ERROR) == static_cast<uint32_t>(KTX_FILE_DATA_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_IS_PIPE) == static_cast<uint32_t>(KTX_FILE_ISPIPE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_OPEN_FAILED) == static_cast<uint32_t>(KTX_FILE_OPEN_FAILED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_OVERFLOW) == static_cast<uint32_t>(KTX_FILE_OVERFLOW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_READ_ERROR) == static_cast<uint32_t>(KTX_FILE_READ_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_SEEK_ERROR) == static_cast<uint32_t>(KTX_FILE_SEEK_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_UNEXPECTED_EOF) == static_cast<uint32_t>(KTX_FILE_UNEXPECTED_EOF));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::FILE_WRITE_ERROR) == static_cast<uint32_t>(KTX_FILE_WRITE_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::GL_ERROR) == static_cast<uint32_t>(KTX_GL_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::INVALID_OPERATION) == static_cast<uint32_t>(KTX_INVALID_OPERATION));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::INVALID_VALUE) == static_cast<uint32_t>(KTX_INVALID_VALUE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::NOT_FOUND) == static_cast<uint32_t>(KTX_NOT_FOUND));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::OUT_OF_MEMORY) == static_cast<uint32_t>(KTX_OUT_OF_MEMORY));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::TRANSCODE_FAILED) == static_cast<uint32_t>(KTX_TRANSCODE_FAILED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UNKNOWN_FILE_FORMAT) == static_cast<uint32_t>(KTX_UNKNOWN_FILE_FORMAT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UNSUPPORTED_TEXTURE_TYPE) == static_cast<uint32_t>(KTX_UNSUPPORTED_TEXTURE_TYPE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::UNSUPPORTED_FEATURE) == static_cast<uint32_t>(KTX_UNSUPPORTED_FEATURE));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::LIBRARY_NOT_LINKED) == static_cast<uint32_t>(KTX_LIBRARY_NOT_LINKED));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::DECOMPRESS_LENGTH_ERROR) == static_cast<uint32_t>(KTX_DECOMPRESS_LENGTH_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::DECOMPRESS_CHECKSUM_ERROR) == static_cast<uint32_t>(KTX_DECOMPRESS_CHECKSUM_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::KtxErrorCode::ERROR_MAX_ENUM) == static_cast<uint32_t>(KTX_ERROR_MAX_ENUM));
    REQUIRE(std::string(ris_ktx2::errorString(ris_ktx2::KtxErrorCode::FILE_OPEN_FAILED)) == std::string(ris_ktxErrorString(KTX_FILE_OPEN_FAILED)));
}

TEST_CASE("cpp - RAII move semantics and reset", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 8;
    info.baseHeight = 4;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
    REQUIRE(tex.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.isValid());
    REQUIRE(tex.isValid());
    REQUIRE(tex.getWidth() == 8);
    REQUIRE(tex.getHeight() == 4);

    // Move construct
    ris_ktx2::Ktx2Texture moved(std::move(tex));
    REQUIRE_FALSE(tex.isValid());
    REQUIRE(moved.isValid());
    REQUIRE(moved.getWidth() == 8);
    REQUIRE(moved.getHeight() == 4);

    // Move assign
    ris_ktx2::Ktx2Texture assigned;
    assigned = std::move(moved);
    REQUIRE_FALSE(moved.isValid());
    REQUIRE(assigned.isValid());
    REQUIRE(assigned.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    assigned.reset();
    REQUIRE_FALSE(assigned.isValid());
}

TEST_CASE("cpp - constructors, setImageFromMemory, metadata, writeToMemory, memory constructor, and createCopy", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 4;
    info.baseHeight = 4;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
    REQUIRE(tex.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.isValid());

    std::vector<uint8_t> pixels(4 * 4 * 4, 0);
    for (size_t i = 0; i < pixels.size(); ++i)
    {
        pixels[i] = static_cast<uint8_t>((i * 7) & 0xFF);
    }
    REQUIRE(tex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.addKVPairString("KTXwriter", "ris-ktx2-cpp-tests") == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.getKVPairCount() >= 1);

    uint32_t valueLen = 0;
    void* value = nullptr;
    REQUIRE(tex.findValue("KTXwriter", &valueLen, &value) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(std::strcmp(static_cast<const char*>(value), "ris-ktx2-cpp-tests") == 0);

    // Deep copy
    ris_ktx2::Ktx2Texture copy;
    REQUIRE(tex.createCopy(copy) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(copy.isValid());
    REQUIRE(copy.getWidth() == 4);
    REQUIRE(copy.getHeight() == 4);
    REQUIRE(copy.getDataSize() == tex.getDataSize());
    REQUIRE(std::memcmp(copy.getData(), tex.getData(), tex.getDataSize()) == 0);

    // Memory round-trip
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(tex.writeToMemory(&bytes, &size) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(bytes != nullptr);
    REQUIRE(size > 0);

    ris_ktx2::Ktx2Texture loaded(bytes, size, ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA);
    REQUIRE(loaded.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::Ktx2Texture::freeMemory(bytes);

    REQUIRE(loaded.isValid());
    REQUIRE(loaded.getWidth() == 4);
    REQUIRE(loaded.getHeight() == 4);
    REQUIRE(loaded.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);
    REQUIRE(std::memcmp(loaded.getData(), pixels.data(), pixels.size()) == 0);

    REQUIRE(loaded.deleteKVPair("KTXwriter") == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(loaded.findValue("KTXwriter", &valueLen, &value) != ris_ktx2::KtxErrorCode::SUCCESS);
}

TEST_CASE("cpp - convertCompact produces 16-bit packed textures without mutating source", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 2;
    info.baseHeight = 1;

    ris_ktx2::Ktx2Texture src(info, ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
    REQUIRE(src.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(src.isValid());

    const std::vector<uint8_t> pixels = {
        0xFF, 0x00, 0x00, 0xFF,
        0x00, 0xFF, 0x00, 0x00,
    };
    REQUIRE(src.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);

    ris_ktx2::Ktx2Texture compact;
    REQUIRE(src.convertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16, compact) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(compact.isValid());
    REQUIRE(compact.getVkFormat() == VK_FORMAT_R5G6B5_UNORM_PACK16);
    REQUIRE(compact.getElementSize() == 2);
    REQUIRE(compact.getDataSize() == 4);
    REQUIRE(src.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    const uint8_t* data = compact.getData();
    REQUIRE(data != nullptr);
    // Pixel 0: pure red -> 0xF800 (LE: 0x00, 0xF8)
    REQUIRE(data[0] == 0x00);
    REQUIRE(data[1] == 0xF8);
    // Pixel 1: pure green -> 0x07E0 (LE: 0xE0, 0x07)
    REQUIRE(data[2] == 0xE0);
    REQUIRE(data[3] == 0x07);
}

TEST_CASE("cpp - file constructor, Basis transcoding, format info, errorString, and WGPU mapping", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture tex("test_files/test_basis_uastc.ktx2", ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA);
    REQUIRE(tex.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.isValid());
    REQUIRE(tex.needsTranscoding());

    REQUIRE(tex.transcodeBasis(ris_ktx2::TranscodeFormat::RGBA32) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE_FALSE(tex.needsTranscoding());
    REQUIRE(tex.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    ris_ktxFormatInfo fmtInfo = {};
    REQUIRE(ris_ktx2::getFormatInfo(VK_FORMAT_BC7_UNORM_BLOCK, fmtInfo) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(fmtInfo.blockWidth == 4);
    REQUIRE(fmtInfo.blockHeight == 4);
    REQUIRE(fmtInfo.blockDepth == 1);
    REQUIRE(fmtInfo.bytesPerBlock == 16);

    REQUIRE(ris_ktx2::getFormatInfo(VK_FORMAT_UNDEFINED, fmtInfo) == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    REQUIRE(ris_ktx2::getWGPUTextureFormat(VK_FORMAT_R8_UNORM) == WGPUTextureFormat_R8Unorm);
    REQUIRE(ris_ktx2::getWGPUTextureFormat(VK_FORMAT_R8G8_SNORM) == WGPUTextureFormat_RG8Snorm);
    REQUIRE(ris_ktx2::getWGPUTextureFormat(VK_FORMAT_BC7_UNORM_BLOCK) == WGPUTextureFormat_BC7RGBAUnorm);
    REQUIRE(ris_ktx2::errorString(ris_ktx2::KtxErrorCode::SUCCESS) != nullptr);
}

TEST_CASE("cpp - ASTC compression and decoding", "[cpp][Ktx2Texture]")
{
    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 8;
    info.baseHeight = 8;

    ris_ktx2::Ktx2Texture tex(info, ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
    REQUIRE(tex.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.isValid());

    std::vector<uint8_t> pixels(8 * 8 * 4, 128);
    REQUIRE(tex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);

    ris_ktx2::AstcParams params;
    params.blockDimension = KTX_PACK_ASTC_BLOCK_DIMENSION_4x4;
    params.qualityLevel = KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST;
    REQUIRE(tex.compressAstcEx(params) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.isCompressed());
    REQUIRE(tex.getVkFormat() == VK_FORMAT_ASTC_4x4_UNORM_BLOCK);

    REQUIRE(tex.decodeAstc() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE_FALSE(tex.isCompressed());
    REQUIRE(tex.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);
}

TEST_CASE("cpp - constructors match the C# Ktx2Texture constructors", "[cpp][Ktx2Texture]")
{
    ris_ktx2::Ktx2Texture fromFile("test_files/test_basis_uastc.ktx2");
    REQUIRE(fromFile.isValid());
    REQUIRE(fromFile.getLastError() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(fromFile.needsTranscoding());

    ris_ktx2::Ktx2Texture missing("definitely_does_not_exist.ktx2");
    REQUIRE_FALSE(missing.isValid());
    REQUIRE(missing.getLastError() == ris_ktx2::KtxErrorCode::FILE_OPEN_FAILED);

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 4;
    info.baseHeight = 2;
    ris_ktx2::Ktx2Texture created(info);
    REQUIRE(created.isValid());
    REQUIRE(created.getWidth() == 4);
    REQUIRE(created.getHeight() == 2);

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(created.writeToMemory(&bytes, &size) == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::Ktx2Texture fromMemory(bytes, size);
    ris_ktx2::Ktx2Texture::freeMemory(bytes);
    REQUIRE(fromMemory.isValid());
    REQUIRE(fromMemory.getVkFormat() == VK_FORMAT_R8G8B8A8_UNORM);

    const uint8_t* noBytes = nullptr;
    ris_ktx2::Ktx2Texture empty(noBytes, 0);
    REQUIRE_FALSE(empty.isValid());
    REQUIRE(empty.getLastError() == ris_ktx2::KtxErrorCode::INVALID_VALUE);
}

TEST_CASE("cpp - UastcFlags values match libktx ktx_pack_uastc_flag_bits_e", "[cpp][UastcFlags]")
{
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_FASTEST) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_FASTEST));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_FASTER) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_FASTER));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_DEFAULT) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_DEFAULT));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_SLOWER) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_SLOWER));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_VERY_SLOW) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_VERYSLOW));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::MAX_LEVEL) == static_cast<uint32_t>(KTX_PACK_UASTC_MAX_LEVEL));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::LEVEL_MASK) == static_cast<uint32_t>(KTX_PACK_UASTC_LEVEL_MASK));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::FAVOR_UASTC_ERROR) == static_cast<uint32_t>(KTX_PACK_UASTC_FAVOR_UASTC_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::FAVOR_BC7_ERROR) == static_cast<uint32_t>(KTX_PACK_UASTC_FAVOR_BC7_ERROR));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::ETC1_FASTER_HINTS) == static_cast<uint32_t>(KTX_PACK_UASTC_ETC1_FASTER_HINTS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::ETC1_FASTEST_HINTS) == static_cast<uint32_t>(KTX_PACK_UASTC_ETC1_FASTEST_HINTS));
    REQUIRE(static_cast<uint32_t>(ris_ktx2::UastcFlags::ETC1_DISABLE_FLIP_AND_INDIVIDUAL) == static_cast<uint32_t>(KTX_PACK_UASTC__ETC1_DISABLE_FLIP_AND_INDIVIDUAL));

    ris_ktx2::UastcFlags combined = ris_ktx2::UastcFlags::LEVEL_FASTER | ris_ktx2::UastcFlags::FAVOR_BC7_ERROR;
    REQUIRE((combined & ris_ktx2::UastcFlags::LEVEL_MASK) == ris_ktx2::UastcFlags::LEVEL_FASTER);
    REQUIRE((combined & ris_ktx2::UastcFlags::FAVOR_BC7_ERROR) == ris_ktx2::UastcFlags::FAVOR_BC7_ERROR);
    combined |= ris_ktx2::UastcFlags::ETC1_FASTER_HINTS;
    REQUIRE((combined & ris_ktx2::UastcFlags::ETC1_FASTER_HINTS) == ris_ktx2::UastcFlags::ETC1_FASTER_HINTS);
}

TEST_CASE("cpp - BasisParams default constructor matches ris_ktxBasisParams_InitDefaults and compressBasisEx works", "[cpp][BasisParams]")
{
    const ris_ktxBasisParams cDefaults = ris_ktxBasisParams_InitDefaults();
    const ris_ktx2::BasisParams cppDefaults;
    REQUIRE(cppDefaults.compressionLevel == cDefaults.compressionLevel);
    REQUIRE(cppDefaults.qualityLevel == cDefaults.qualityLevel);
    REQUIRE(cppDefaults.normalMap == (cDefaults.normalMap != 0));
    REQUIRE(cppDefaults.threadCount == cDefaults.threadCount);
    REQUIRE(cppDefaults.uastc == (cDefaults.uastc != 0));
    REQUIRE(static_cast<uint32_t>(cppDefaults.uastcFlags) == static_cast<uint32_t>(cDefaults.uastcFlags));
    REQUIRE(cppDefaults.uastcRDO == (cDefaults.uastcRDO != 0));
    REQUIRE(cppDefaults.uastcRDOQualityScalar == cDefaults.uastcRDOQualityScalar);
    REQUIRE(cppDefaults.verbose == (cDefaults.verbose != 0));
    for (int i = 0; i < 4; ++i) REQUIRE(cppDefaults.inputSwizzle[i] == cDefaults.inputSwizzle[i]);

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 4;
    info.baseHeight = 4;
    std::vector<uint8_t> pixels(4 * 4 * 4, 200);

    ris_ktx2::Ktx2Texture etc1sTex(info);
    REQUIRE(etc1sTex.isValid());
    REQUIRE(etc1sTex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::BasisParams etc1sParams;
    etc1sParams.compressionLevel = 2;
    etc1sParams.qualityLevel = 128;
    etc1sParams.threadCount = 1;
    REQUIRE(etc1sTex.compressBasisEx(etc1sParams) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(etc1sTex.needsTranscoding());
    REQUIRE(etc1sTex.getColorModel() == ris_ktx2::ColorModel::ETC1S);

    ris_ktx2::Ktx2Texture uastcTex(info);
    REQUIRE(uastcTex.isValid());
    REQUIRE(uastcTex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::BasisParams uastcParams;
    uastcParams.uastc = true;
    uastcParams.uastcFlags = ris_ktx2::UastcFlags::LEVEL_FASTEST | ris_ktx2::UastcFlags::FAVOR_UASTC_ERROR;
    uastcParams.threadCount = 1;
    REQUIRE(uastcTex.compressBasisEx(uastcParams) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(uastcTex.needsTranscoding());
    REQUIRE(uastcTex.getColorModel() == ris_ktx2::ColorModel::UASTC);
}

TEST_CASE("cpp - setTransferFunction and setPrimaries round-trip with getters", "[cpp][dfd]")
{
    ris_ktx2::Ktx2Texture empty;
    REQUIRE(empty.setTransferFunction(ris_ktx2::TransferFunction::LINEAR) == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    REQUIRE(empty.setPrimaries(ris_ktx2::Primaries::BT709) == ris_ktx2::KtxErrorCode::INVALID_VALUE);

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 4;
    info.baseHeight = 4;

    ris_ktx2::Ktx2Texture tex(info);
    REQUIRE(tex.isValid());

    // libktx forbids setting SRGB transfer on a non-SRGB VkFormat
    REQUIRE(tex.setTransferFunction(ris_ktx2::TransferFunction::SRGB) == ris_ktx2::KtxErrorCode::INVALID_OPERATION);

    REQUIRE(tex.setTransferFunction(ris_ktx2::TransferFunction::ITU) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.getTransferFunction() == ris_ktx2::TransferFunction::ITU);

    REQUIRE(tex.setTransferFunction(ris_ktx2::TransferFunction::LINEAR) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.getTransferFunction() == ris_ktx2::TransferFunction::LINEAR);

    REQUIRE(tex.setPrimaries(ris_ktx2::Primaries::DISPLAY_P3) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.getPrimaries() == ris_ktx2::Primaries::DISPLAY_P3);

    REQUIRE(tex.setPrimaries(ris_ktx2::Primaries::BT709) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(tex.getPrimaries() == ris_ktx2::Primaries::BT709);
}

TEST_CASE("cpp - extended AstcParams and BasisParams defaults and compression", "[cpp][AstcParams][BasisParams]")
{
    const ris_ktxAstcParams cAstc = ris_ktxAstcParams_InitDefaults();
    const ris_ktx2::AstcParams cppAstc;
    REQUIRE(cppAstc.perceptual == (cAstc.perceptual != 0));

    const ris_ktxBasisParams cBasis = ris_ktxBasisParams_InitDefaults();
    const ris_ktx2::BasisParams cppBasis;
    REQUIRE(cppBasis.maxEndpoints == cBasis.maxEndpoints);
    REQUIRE(cppBasis.endpointRDOThreshold == cBasis.endpointRDOThreshold);
    REQUIRE(cppBasis.maxSelectors == cBasis.maxSelectors);
    REQUIRE(cppBasis.selectorRDOThreshold == cBasis.selectorRDOThreshold);
    REQUIRE(cppBasis.noEndpointRDO == (cBasis.noEndpointRDO != 0));
    REQUIRE(cppBasis.noSelectorRDO == (cBasis.noSelectorRDO != 0));
    REQUIRE(cppBasis.separateRGToRGB_A == (cBasis.separateRGToRGB_A != 0));
    REQUIRE(cppBasis.preSwizzle == (cBasis.preSwizzle != 0));
    REQUIRE(cppBasis.uastcRDODictSize == cBasis.uastcRDODictSize);
    REQUIRE(cppBasis.uastcRDOMaxSmoothBlockErrorScale == cBasis.uastcRDOMaxSmoothBlockErrorScale);
    REQUIRE(cppBasis.uastcRDOMaxSmoothBlockStdDev == cBasis.uastcRDOMaxSmoothBlockStdDev);
    REQUIRE(cppBasis.uastcRDODontFavorSimplerModes == (cBasis.uastcRDODontFavorSimplerModes != 0));
    REQUIRE(cppBasis.uastcRDONoMultithreading == (cBasis.uastcRDONoMultithreading != 0));

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 8;
    info.baseHeight = 8;
    std::vector<uint8_t> pixels(8 * 8 * 4, 160);

    // ASTC perceptual
    ris_ktx2::Ktx2Texture astcTex(info);
    REQUIRE(astcTex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::AstcParams astcParams;
    astcParams.mode = ris_ktx2::AstcEncoderMode::LDR;
    astcParams.perceptual = true;
    astcParams.threadCount = 1;
    REQUIRE(astcTex.compressAstcEx(astcParams) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(astcTex.getColorModel() == ris_ktx2::ColorModel::ASTC);

    // ETC1S tuning
    ris_ktx2::Ktx2Texture etc1sTex(info);
    REQUIRE(etc1sTex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::BasisParams etc1sParams;
    etc1sParams.compressionLevel = 2;
    etc1sParams.maxEndpoints = 64;
    etc1sParams.maxSelectors = 64;
    etc1sParams.endpointRDOThreshold = 1.5f;
    etc1sParams.selectorRDOThreshold = 1.75f;
    etc1sParams.noEndpointRDO = true;
    etc1sParams.noSelectorRDO = true;
    etc1sParams.separateRGToRGB_A = true;
    etc1sParams.threadCount = 1;
    REQUIRE(etc1sTex.compressBasisEx(etc1sParams) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(etc1sTex.getColorModel() == ris_ktx2::ColorModel::ETC1S);

    // UASTC RDO tuning + preSwizzle
    ris_ktx2::Ktx2Texture uastcTex(info);
    REQUIRE(uastcTex.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(uastcTex.addKVPairString("KTXswizzle", "rgba") == ris_ktx2::KtxErrorCode::SUCCESS);
    ris_ktx2::BasisParams uastcParams;
    uastcParams.uastc = true;
    uastcParams.uastcFlags = ris_ktx2::UastcFlags::LEVEL_FASTEST;
    uastcParams.preSwizzle = true;
    uastcParams.uastcRDO = true;
    uastcParams.uastcRDOQualityScalar = 1.5f;
    uastcParams.uastcRDODictSize = 1024;
    uastcParams.uastcRDOMaxSmoothBlockErrorScale = 10.0f;
    uastcParams.uastcRDOMaxSmoothBlockStdDev = 18.0f;
    uastcParams.uastcRDODontFavorSimplerModes = true;
    uastcParams.uastcRDONoMultithreading = true;
    uastcParams.threadCount = 1;
    REQUIRE(uastcTex.compressBasisEx(uastcParams) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(uastcTex.getColorModel() == ris_ktx2::ColorModel::UASTC);
}

TEST_CASE("cpp - deferred loadImageData, loadDeflatedImageData, and getDataSizeUncompressed", "[cpp][deferred]")
{
    ris_ktx2::Ktx2Texture empty;
    REQUIRE(empty.getDataSizeUncompressed() == 0);
    REQUIRE(empty.loadImageData() == ris_ktx2::KtxErrorCode::INVALID_VALUE);
    REQUIRE(empty.loadDeflatedImageData() == ris_ktx2::KtxErrorCode::INVALID_VALUE);

    ris_ktx2::TextureCreateInfo info;
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 8;
    info.baseHeight = 8;

    std::vector<uint8_t> pixels(8 * 8 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 29 + 11) & 0xFF);

    ris_ktx2::Ktx2Texture src(info);
    REQUIRE(src.isValid());
    REQUIRE(src.setImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(src.deflateZstd(3) == ris_ktx2::KtxErrorCode::SUCCESS);

    uint8_t* rawBytes = nullptr;
    size_t rawSize = 0;
    REQUIRE(src.writeToMemory(&rawBytes, &rawSize) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(rawBytes != nullptr);

    // Deferred load into internal storage
    ris_ktx2::Ktx2Texture deferred(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NO_FLAGS);
    REQUIRE(deferred.isValid());
    REQUIRE(deferred.getWidth() == 8);
    REQUIRE(deferred.getHeight() == 8);
    REQUIRE(deferred.getSupercompressionScheme() == ris_ktx2::SupercompressionScheme::ZSTD);
    REQUIRE(deferred.getPData() == nullptr);
    REQUIRE(deferred.getDataSizeUncompressed() == pixels.size());

    REQUIRE(deferred.loadImageData() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(deferred.getPData() != nullptr);
    REQUIRE(deferred.getDataSize() == pixels.size());
    REQUIRE(std::memcmp(deferred.getData(), pixels.data(), pixels.size()) == 0);

    // Deferred load into caller-provided buffer
    ris_ktx2::Ktx2Texture deferredBufTex(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NO_FLAGS);
    REQUIRE(deferredBufTex.isValid());
    std::vector<uint8_t> outBuf(deferredBufTex.getDataSizeUncompressed(), 0);
    REQUIRE(deferredBufTex.loadImageData(outBuf.data(), outBuf.size()) == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(outBuf == pixels);

    // Deferred loadDeflatedImageData into internal storage
    ris_ktx2::Ktx2Texture deflatedTex(rawBytes, rawSize, ris_ktx2::TextureCreateFlags::NO_FLAGS);
    REQUIRE(deflatedTex.isValid());
    REQUIRE(deflatedTex.loadDeflatedImageData() == ris_ktx2::KtxErrorCode::SUCCESS);
    REQUIRE(deflatedTex.getPData() != nullptr);
    REQUIRE(deflatedTex.getDataSize() > 0);

    ris_ktx2::Ktx2Texture::freeMemory(rawBytes);
}

#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <cstdio>
#include <cstring>
#include <vector>
#include "test_utilities.hpp"

// Creates a 4x4 RGBA8 texture filled with a simple pattern.
static ktxTexture2* createTestTexture(VkFormat vkFormat, uint32_t numLayers, uint32_t isArray)
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = vkFormat;
    createInfo.baseWidth = 4;
    createInfo.baseHeight = 4;
    createInfo.numLayers = numLayers;
    createInfo.isArray = isArray;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(texture != nullptr);

    std::vector<uint8_t> pixels(4 * 4 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
    {
        pixels[i] = static_cast<uint8_t>(i * 7);
    }
    for (uint32_t layer = 0; layer < numLayers; ++layer)
    {
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, layer, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);
    }
    return texture;
}

// ---------------------------------------------------------------------------
// ris_ktxTexture2_WriteToMemory / ris_ktxTexture2_CreateFromMemory
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - WriteToMemory and CreateFromMemory round trip",
          "[ris_ktxTexture2_WriteToMemory][ris_ktxTexture2_CreateFromMemory]")
{
    ktxTexture2* texture = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(texture, &bytes, &size) == KTX_SUCCESS);
    REQUIRE(bytes != nullptr);
    REQUIRE(size > 0);

    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    REQUIRE(loaded != nullptr);
    ris_ktxTexture2_FreeMemory(bytes);

    REQUIRE(ris_ktxTexture2_GetWidth(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetHeight(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetNumLevels(loaded) == 1);
    REQUIRE(ris_ktxTexture2_GetVkFormat(loaded) == VK_FORMAT_R8G8B8A8_UNORM);
    REQUIRE(ris_ktxTexture2_GetDataSize(loaded) == ris_ktxTexture2_GetDataSize(texture));
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(loaded), ris_ktxTexture2_GetData(texture), ris_ktxTexture2_GetDataSize(texture)) == 0);

    ris_ktxTexture2_Destroy(loaded);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - CreateFromMemory rejects null and invalid data",
          "[ris_ktxTexture2_CreateFromMemory]")
{
    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(nullptr, 10, KTX_TEXTURE_CREATE_NO_FLAGS, &texture) == KTX_INVALID_VALUE);

    const uint8_t garbage[64] = { 1, 2, 3 };
    REQUIRE(ris_ktxTexture2_CreateFromMemory(garbage, sizeof(garbage), KTX_TEXTURE_CREATE_NO_FLAGS, &texture) != KTX_SUCCESS);
}

TEST_CASE("ktx ai - WriteToMemory rejects null arguments",
          "[ris_ktxTexture2_WriteToMemory]")
{
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(nullptr, &bytes, &size) == KTX_INVALID_VALUE);
    ris_ktxTexture2_FreeMemory(nullptr); // must be a no-op
}

TEST_CASE("ktx ai - Deflated textures survive a memory round trip",
          "[ris_ktxTexture2_DeflateZstd][ris_ktxTexture2_DeflateZLIB][ris_ktxTexture2_CreateFromMemory]")
{
    ktxSupercmpScheme expected = KTX_SS_NONE;
    ktxTexture2* texture = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);
    const size_t originalSize = ris_ktxTexture2_GetDataSize(texture);
    std::vector<uint8_t> original(ris_ktxTexture2_GetData(texture), ris_ktxTexture2_GetData(texture) + originalSize);

    SECTION("Zstd")
    {
        REQUIRE(ris_ktxTexture2_DeflateZstd(texture, 10) == KTX_SUCCESS);
        expected = KTX_SS_ZSTD;
    }
    SECTION("ZLIB")
    {
        REQUIRE(ris_ktxTexture2_DeflateZLIB(texture, 6) == KTX_SUCCESS);
        expected = KTX_SS_ZLIB;
    }
    REQUIRE(ris_ktxTexture2_GetSupercompressionScheme(texture) == expected);

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(texture, &bytes, &size) == KTX_SUCCESS);

    // Without loading the image data the stored scheme is reported.
    ktxTexture2* header = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_NO_FLAGS, &header) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetSupercompressionScheme(header) == expected);
    ris_ktxTexture2_Destroy(header);

    // Loading the image data inflates it, and libktx then reports KTX_SS_NONE.
    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    ris_ktxTexture2_FreeMemory(bytes);

    REQUIRE(ris_ktxTexture2_GetSupercompressionScheme(loaded) == KTX_SS_NONE);
    REQUIRE(ris_ktxTexture2_GetDataSize(loaded) == originalSize);
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(loaded), original.data(), originalSize) == 0);

    ris_ktxTexture2_Destroy(loaded);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - Basis file loaded from memory can be transcoded",
          "[ris_ktxTexture2_CreateFromMemory][ris_ktxTexture2_TranscodeBasis]")
{
    ktxTexture2* fromFile = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromNamedFile(TEST_KTX_BASIS_UASTC, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &fromFile) == KTX_SUCCESS);
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(fromFile, &bytes, &size) == KTX_SUCCESS);
    ris_ktxTexture2_Destroy(fromFile);

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &texture) == KTX_SUCCESS);
    ris_ktxTexture2_FreeMemory(bytes);

    REQUIRE(ris_ktxTexture2_NeedsTranscoding(texture) == 1);
    REQUIRE(ris_ktxTexture2_TranscodeBasis(texture, KTX_TTF_RGBA32, 0) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_NeedsTranscoding(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetVkFormat(texture) != VK_FORMAT_UNDEFINED);

    ris_ktxTexture2_Destroy(texture);
}

// ---------------------------------------------------------------------------
// Metadata
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - GetNumLayers and IsArray",
          "[ris_ktxTexture2_GetNumLayers][ris_ktxTexture2_IsArray]")
{
    ktxTexture2* single = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);
    REQUIRE(ris_ktxTexture2_GetNumLayers(single) == 1);
    REQUIRE(ris_ktxTexture2_IsArray(single) == 0);
    ris_ktxTexture2_Destroy(single);

    ktxTexture2* array = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 3, 1);
    REQUIRE(ris_ktxTexture2_GetNumLayers(array) == 3);
    REQUIRE(ris_ktxTexture2_IsArray(array) == 1);
    ris_ktxTexture2_Destroy(array);

    REQUIRE(ris_ktxTexture2_GetNumLayers(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_IsArray(nullptr) == 0);
}

TEST_CASE("ktx ai - GetNumFaces and IsCubemap, including write and load",
          "[ris_ktxTexture2_GetNumFaces][ris_ktxTexture2_IsCubemap]")
{
    ktxTexture2* flat = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);
    REQUIRE(ris_ktxTexture2_GetNumFaces(flat) == 1);
    REQUIRE(ris_ktxTexture2_IsCubemap(flat) == 0);
    ris_ktxTexture2_Destroy(flat);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 4;
    createInfo.baseHeight = 4;
    createInfo.numFaces = 6;

    ktxTexture2* cube = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &cube) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetNumFaces(cube) == 6);
    REQUIRE(ris_ktxTexture2_IsCubemap(cube) == 1);

    // Face order is +X, -X, +Y, -Y, +Z, -Z (face index 0..5), same as GL and WebGPU.
    for (uint32_t face = 0; face < 6; ++face)
    {
        std::vector<uint8_t> pixels(4 * 4 * 4, static_cast<uint8_t>(face + 1));
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(cube, 0, 0, face, pixels.data(), pixels.size()) == KTX_SUCCESS);
    }

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(cube, &bytes, &size) == KTX_SUCCESS);
    ris_ktxTexture2_Destroy(cube);

    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    ris_ktxTexture2_FreeMemory(bytes);
    REQUIRE(ris_ktxTexture2_GetNumFaces(loaded) == 6);
    REQUIRE(ris_ktxTexture2_IsCubemap(loaded) == 1);
    REQUIRE(ris_ktxTexture2_GetWidth(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetHeight(loaded) == 4);

    size_t offset = 0;
    REQUIRE(ris_ktxTexture2_GetImageOffset(loaded, 0, 0, 5, &offset) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetPData(loaded)[offset] == 6); // face 5 filled with 6
    REQUIRE(ris_ktxTexture2_GetPData(loaded)[0] == 1); // face 0 filled with 1
    ris_ktxTexture2_Destroy(loaded);

    REQUIRE(ris_ktxTexture2_GetNumFaces(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_IsCubemap(nullptr) == 0);
}

TEST_CASE("ktx ai - GetTransferFunction_e follows the vkFormat",
          "[ris_ktxTexture2_GetTransferFunction_e]")
{
    ktxTexture2* srgb = createTestTexture(VK_FORMAT_R8G8B8A8_SRGB, 1, 0);
    REQUIRE(ris_ktxTexture2_GetTransferFunction_e(srgb) == KHR_DF_TRANSFER_SRGB);
    ris_ktxTexture2_Destroy(srgb);

    ktxTexture2* linear = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);
    REQUIRE(ris_ktxTexture2_GetTransferFunction_e(linear) == KHR_DF_TRANSFER_LINEAR);
    ris_ktxTexture2_Destroy(linear);

    REQUIRE(ris_ktxTexture2_GetTransferFunction_e(nullptr) == KHR_DF_TRANSFER_UNSPECIFIED);
}

// ---------------------------------------------------------------------------
// ris_ktxTexture2_DecodeAstc
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - CompressAstcEx then DecodeAstc returns RGBA8",
          "[ris_ktxTexture2_CompressAstcEx][ris_ktxTexture2_DecodeAstc]")
{
    ktxTexture2* texture = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);

    ris_ktxAstcParams params = ris_ktxAstcParams_InitDefaults();
    params.blockDimension = KTX_PACK_ASTC_BLOCK_DIMENSION_6x6;
    params.qualityLevel = KTX_PACK_ASTC_QUALITY_LEVEL_FASTEST;
    params.mode = KTX_PACK_ASTC_ENCODER_MODE_LDR;
    params.threadCount = 2;
    REQUIRE(ris_ktxTexture2_CompressAstcEx(texture, &params) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetVkFormat(texture) == VK_FORMAT_ASTC_6x6_UNORM_BLOCK);

    REQUIRE(ris_ktxTexture2_DecodeAstc(texture) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetVkFormat(texture) == VK_FORMAT_R8G8B8A8_UNORM);
    REQUIRE(ris_ktxTexture2_GetDataSize(texture) == 4 * 4 * 4);

    // Not ASTC any more.
    REQUIRE(ris_ktxTexture2_DecodeAstc(texture) != KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_DecodeAstc(nullptr) == KTX_INVALID_VALUE);

    ris_ktxTexture2_Destroy(texture);
}

// ---------------------------------------------------------------------------
// ris_ktxGetFormatInfo
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - GetFormatInfo reports block layouts",
          "[ris_ktxGetFormatInfo]")
{
    ris_ktxFormatInfo info = {};

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R8G8B8A8_SRGB, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.blockDepth == 1);
    REQUIRE(info.bytesPerBlock == 4);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_BC7_UNORM_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 4);
    REQUIRE(info.blockHeight == 4);
    REQUIRE(info.blockDepth == 1);
    REQUIRE(info.bytesPerBlock == 16);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_ASTC_6x5_SRGB_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 6);
    REQUIRE(info.blockHeight == 5);
    REQUIRE(info.bytesPerBlock == 16);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R8_UNORM, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.bytesPerBlock == 1);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R8G8_UNORM, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.bytesPerBlock == 2);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_BC4_UNORM_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 4);
    REQUIRE(info.blockHeight == 4);
    REQUIRE(info.bytesPerBlock == 8);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_BC5_UNORM_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 4);
    REQUIRE(info.blockHeight == 4);
    REQUIRE(info.bytesPerBlock == 16);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_EAC_R11_UNORM_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 4);
    REQUIRE(info.blockHeight == 4);
    REQUIRE(info.bytesPerBlock == 8);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_EAC_R11G11_UNORM_BLOCK, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 4);
    REQUIRE(info.blockHeight == 4);
    REQUIRE(info.bytesPerBlock == 16);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R4G4B4A4_UNORM_PACK16, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.bytesPerBlock == 2);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R5G6B5_UNORM_PACK16, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.bytesPerBlock == 2);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R5G5B5A1_UNORM_PACK16, &info) == KTX_SUCCESS);
    REQUIRE(info.blockWidth == 1);
    REQUIRE(info.blockHeight == 1);
    REQUIRE(info.bytesPerBlock == 2);

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_UNDEFINED, &info) != KTX_SUCCESS);
    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R8G8B8A8_UNORM, nullptr) == KTX_INVALID_VALUE);
}

// ---------------------------------------------------------------------------
// ris_ktxTexture2_GLUpload / ris_ktxErrorString
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - GLUpload rejects null arguments",
          "[ris_ktxTexture2_GLUpload]")
{
    GLuint glTexture = 0;
    GLenum glTarget = 0;
    GLenum glError = 0;
    REQUIRE(ris_ktxTexture2_GLUpload(nullptr, &glTexture, &glTarget, &glError) == KTX_INVALID_VALUE);
}

TEST_CASE("ktx ai - ErrorString returns a message",
          "[ris_ktxErrorString]")
{
    const char* message = ris_ktxErrorString(KTX_INVALID_VALUE);
    REQUIRE(message != nullptr);
    REQUIRE(std::strlen(message) > 0);
}

// ---------------------------------------------------------------------------
// DFD Setters (SetTransferFunction / SetOETF / SetPrimaries)
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - DFD setters round-trip transfer function, OETF, and primaries",
          "[ris_ktxTexture2_SetTransferFunction][ris_ktxTexture2_SetOETF][ris_ktxTexture2_SetPrimaries]")
{
    REQUIRE(ris_ktxTexture2_SetTransferFunction(nullptr, KHR_DF_TRANSFER_LINEAR) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_SetOETF(nullptr, KHR_DF_TRANSFER_SRGB) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_SetPrimaries(nullptr, KHR_DF_PRIMARIES_BT709) == KTX_INVALID_VALUE);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 4;
    createInfo.baseHeight = 4;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(texture != nullptr);

    // libktx forbids setting SRGB transfer on a non-SRGB VkFormat
    REQUIRE(ris_ktxTexture2_SetTransferFunction(texture, KHR_DF_TRANSFER_SRGB) == KTX_INVALID_OPERATION);

    REQUIRE(ris_ktxTexture2_SetTransferFunction(texture, KHR_DF_TRANSFER_ITU) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetTransferFunction_e(texture) == KHR_DF_TRANSFER_ITU);

    REQUIRE(ris_ktxTexture2_SetOETF(texture, KHR_DF_TRANSFER_LINEAR) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetTransferFunction_e(texture) == KHR_DF_TRANSFER_LINEAR);

    REQUIRE(ris_ktxTexture2_SetPrimaries(texture, KHR_DF_PRIMARIES_DISPLAYP3) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetPrimaries_e(texture) == KHR_DF_PRIMARIES_DISPLAYP3);

    REQUIRE(ris_ktxTexture2_SetPrimaries(texture, KHR_DF_PRIMARIES_BT2020) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetPrimaries_e(texture) == KHR_DF_PRIMARIES_BT2020);

    ris_ktxTexture2_Destroy(texture);
}

// ---------------------------------------------------------------------------
// Extended AstcParams (perceptual) and BasisParams fields (C API)
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - AstcParams perceptual and extended BasisParams compress cleanly",
          "[ris_ktxAstcParams][ris_ktxBasisParams]")
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;

    std::vector<uint8_t> pixels(8 * 8 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 37) & 0xFF);

    // ASTC with perceptual = 1
    {
        ktxTexture2* texture = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);

        ris_ktxAstcParams astcParams = ris_ktxAstcParams_InitDefaults();
        REQUIRE(astcParams.perceptual == 0);
        astcParams.perceptual = 1;
        astcParams.threadCount = 1;
        REQUIRE(ris_ktxTexture2_CompressAstcEx(texture, &astcParams) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetColorModel_e(texture) == KHR_DF_MODEL_ASTC);
        ris_ktxTexture2_Destroy(texture);
    }

    // ETC1S with manual maxEndpoints, maxSelectors, RDO thresholds, noEndpointRDO, noSelectorRDO, separateRGToRGB_A, inputSwizzle
    {
        ktxTexture2* texture = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);

        ris_ktxBasisParams basisParams = ris_ktxBasisParams_InitDefaults();
        basisParams.compressionLevel = KTX_ETC1S_DEFAULT_COMPRESSION_LEVEL;
        basisParams.maxEndpoints = 64;
        basisParams.maxSelectors = 64;
        basisParams.endpointRDOThreshold = 1.5f;
        basisParams.selectorRDOThreshold = 1.75f;
        basisParams.noEndpointRDO = 1;
        basisParams.noSelectorRDO = 1;
        basisParams.separateRGToRGB_A = 1;
        basisParams.inputSwizzle[0] = 'r';
        basisParams.inputSwizzle[1] = 'g';
        basisParams.inputSwizzle[2] = 'b';
        basisParams.inputSwizzle[3] = 'a';
        basisParams.threadCount = 1;

        REQUIRE(ris_ktxTexture2_CompressBasisEx(texture, &basisParams) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetColorModel_e(texture) == KHR_DF_MODEL_ETC1S);
        ris_ktxTexture2_Destroy(texture);
    }

    // UASTC with preSwizzle + RDO tuning fields
    {
        ktxTexture2* texture = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_AddKVPairString(texture, "KTXswizzle", "bgra") == KTX_SUCCESS);

        ris_ktxBasisParams basisParams = ris_ktxBasisParams_InitDefaults();
        basisParams.uastc = 1;
        basisParams.uastcFlags = KTX_PACK_UASTC_LEVEL_FASTEST;
        basisParams.preSwizzle = 1;
        basisParams.uastcRDO = 1;
        basisParams.uastcRDOQualityScalar = 1.25f;
        basisParams.uastcRDODictSize = 1024;
        basisParams.uastcRDOMaxSmoothBlockErrorScale = 12.0f;
        basisParams.uastcRDOMaxSmoothBlockStdDev = 20.0f;
        basisParams.uastcRDODontFavorSimplerModes = 1;
        basisParams.uastcRDONoMultithreading = 1;
        basisParams.threadCount = 1;

        REQUIRE(ris_ktxTexture2_CompressBasisEx(texture, &basisParams) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetColorModel_e(texture) == KHR_DF_MODEL_UASTC);
        ris_ktxTexture2_Destroy(texture);
    }
}

// ---------------------------------------------------------------------------
// Deferred Loading (LoadImageData / LoadDeflatedImageData / GetDataSizeUncompressed)
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - deferred LoadImageData, LoadDeflatedImageData, and GetDataSizeUncompressed",
          "[ris_ktxTexture2_LoadImageData][ris_ktxTexture2_LoadDeflatedImageData][ris_ktxTexture2_GetDataSizeUncompressed]")
{
    REQUIRE(ris_ktxTexture2_GetDataSizeUncompressed(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_LoadImageData(nullptr, nullptr, 0) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_LoadDeflatedImageData(nullptr, nullptr, 0) == KTX_INVALID_VALUE);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;

    std::vector<uint8_t> pixels(8 * 8 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 19 + 5) & 0xFF);

    ktxTexture2* src = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_DeflateZstd(src, 3) == KTX_SUCCESS);

    uint8_t* ktxBytes = nullptr;
    size_t ktxSize = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(src, &ktxBytes, &ktxSize) == KTX_SUCCESS);
    REQUIRE(ktxBytes != nullptr);
    ris_ktxTexture2_Destroy(src);

    // Load header only (KTX_TEXTURE_CREATE_NO_FLAGS), then LoadImageData into internal storage
    ktxTexture2* deferred = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(ktxBytes, ktxSize, KTX_TEXTURE_CREATE_NO_FLAGS, &deferred) == KTX_SUCCESS);
    REQUIRE(deferred != nullptr);
    REQUIRE(ris_ktxTexture2_GetWidth(deferred) == 8);
    REQUIRE(ris_ktxTexture2_GetHeight(deferred) == 8);
    REQUIRE(ris_ktxTexture2_GetSupercompressionScheme(deferred) == KTX_SS_ZSTD);
    REQUIRE(ris_ktxTexture2_GetPData(deferred) == nullptr);
    REQUIRE(ris_ktxTexture2_GetDataSizeUncompressed(deferred) == pixels.size());

    REQUIRE(ris_ktxTexture2_LoadImageData(deferred, nullptr, 0) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetPData(deferred) != nullptr);
    REQUIRE(ris_ktxTexture2_GetDataSize(deferred) == pixels.size());
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(deferred), pixels.data(), pixels.size()) == 0);
    ris_ktxTexture2_Destroy(deferred);

    // Load deflated data into internal storage
    ktxTexture2* deflatedTex = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(ktxBytes, ktxSize, KTX_TEXTURE_CREATE_NO_FLAGS, &deflatedTex) == KTX_SUCCESS);
    REQUIRE(deflatedTex != nullptr);
    REQUIRE(ris_ktxTexture2_GetDataSizeUncompressed(deflatedTex) == pixels.size());
    REQUIRE(ris_ktxTexture2_LoadDeflatedImageData(deflatedTex, nullptr, 0) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetPData(deflatedTex) != nullptr);
    REQUIRE(ris_ktxTexture2_GetDataSize(deflatedTex) > 0);
    ris_ktxTexture2_Destroy(deflatedTex);

    ris_ktxTexture2_FreeMemory(ktxBytes);
}


// ---------------------------------------------------------------------------
// Stream / stdio I/O (CreateFromStdioStream / CreateFromStream /
// SetImageFromStdioStream / WriteToStdioStream / WriteToStream)
// ---------------------------------------------------------------------------

// Minimal custom ktxStream backed by a growable in-memory buffer.
struct MemoryKtxStream
{
    ktxStream stream;
    std::vector<uint8_t> bytes;
    size_t pos;
    int destructCount;
};

static MemoryKtxStream* memoryStreamSelf(ktxStream* str)
{
    return static_cast<MemoryKtxStream*>(str->data.custom_ptr.address);
}

static KTX_error_code memoryStreamRead(ktxStream* str, void* dst, const ktx_size_t count)
{
    MemoryKtxStream* self = memoryStreamSelf(str);
    if (self->pos + count > self->bytes.size()) return KTX_FILE_UNEXPECTED_EOF;
    std::memcpy(dst, self->bytes.data() + self->pos, count);
    self->pos += count;
    return KTX_SUCCESS;
}

static KTX_error_code memoryStreamSkip(ktxStream* str, const ktx_size_t count)
{
    MemoryKtxStream* self = memoryStreamSelf(str);
    if (self->pos + count > self->bytes.size()) return KTX_FILE_UNEXPECTED_EOF;
    self->pos += count;
    return KTX_SUCCESS;
}

static KTX_error_code memoryStreamWrite(ktxStream* str, const void* src, const ktx_size_t size,
                                        const ktx_size_t count)
{
    MemoryKtxStream* self = memoryStreamSelf(str);
    const size_t total = size * count;
    if (self->pos + total > self->bytes.size()) self->bytes.resize(self->pos + total);
    std::memcpy(self->bytes.data() + self->pos, src, total);
    self->pos += total;
    return KTX_SUCCESS;
}

static KTX_error_code memoryStreamGetPos(ktxStream* str, ktx_off_t* const offset)
{
    *offset = static_cast<ktx_off_t>(memoryStreamSelf(str)->pos);
    return KTX_SUCCESS;
}

static KTX_error_code memoryStreamSetPos(ktxStream* str, const ktx_off_t offset)
{
    MemoryKtxStream* self = memoryStreamSelf(str);
    if (offset < 0 || static_cast<size_t>(offset) > self->bytes.size()) return KTX_INVALID_OPERATION;
    self->pos = static_cast<size_t>(offset);
    return KTX_SUCCESS;
}

static KTX_error_code memoryStreamGetSize(ktxStream* str, ktx_size_t* const size)
{
    *size = memoryStreamSelf(str)->bytes.size();
    return KTX_SUCCESS;
}

static void memoryStreamDestruct(ktxStream* str)
{
    ++memoryStreamSelf(str)->destructCount;
}

static void initMemoryStream(MemoryKtxStream& mem)
{
    mem.pos = 0;
    mem.destructCount = 0;
    std::memset(&mem.stream, 0, sizeof(mem.stream));
    mem.stream.read = memoryStreamRead;
    mem.stream.skip = memoryStreamSkip;
    mem.stream.write = memoryStreamWrite;
    mem.stream.getpos = memoryStreamGetPos;
    mem.stream.setpos = memoryStreamSetPos;
    mem.stream.getsize = memoryStreamGetSize;
    mem.stream.destruct = memoryStreamDestruct;
    mem.stream.type = eStreamTypeCustom;
    // libktx asserts that the stream data pointer is non-null; point it at the owner.
    mem.stream.data.custom_ptr.address = &mem;
}

TEST_CASE("ktx ai - SetImageFromStdioStream, WriteToStdioStream and CreateFromStdioStream round trip",
          "[ris_ktxTexture2_SetImageFromStdioStream][ris_ktxTexture2_WriteToStdioStream][ris_ktxTexture2_CreateFromStdioStream]")
{
    std::vector<uint8_t> pixels(4 * 4 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<uint8_t>((i * 13 + 3) & 0xFF);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 4;
    createInfo.baseHeight = 4;
    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);

    FILE* src = std::tmpfile();
    REQUIRE(src != nullptr);
    REQUIRE(std::fwrite(pixels.data(), 1, pixels.size(), src) == pixels.size());
    std::rewind(src);
    REQUIRE(ris_ktxTexture2_SetImageFromStdioStream(texture, 0, 0, 0, src, pixels.size()) == KTX_SUCCESS);
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(texture), pixels.data(), pixels.size()) == 0);
    std::fclose(src);

    FILE* dst = std::tmpfile();
    REQUIRE(dst != nullptr);
    REQUIRE(ris_ktxTexture2_WriteToStdioStream(texture, dst) == KTX_SUCCESS);
    std::rewind(dst);

    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromStdioStream(dst, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    REQUIRE(loaded != nullptr);
    REQUIRE(ris_ktxTexture2_GetWidth(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetHeight(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetDataSize(loaded) == pixels.size());
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(loaded), pixels.data(), pixels.size()) == 0);

    // The stdio streams stay open and owned by the caller.
    REQUIRE(std::ftell(dst) >= 0);
    std::fclose(dst);
    ris_ktxTexture2_Destroy(loaded);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - stdio stream functions reject null arguments",
          "[ris_ktxTexture2_CreateFromStdioStream][ris_ktxTexture2_SetImageFromStdioStream][ris_ktxTexture2_WriteToStdioStream]")
{
    ktxTexture2* texture = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);
    FILE* file = std::tmpfile();
    REQUIRE(file != nullptr);

    ktxTexture2* loaded = reinterpret_cast<ktxTexture2*>(1);
    REQUIRE(ris_ktxTexture2_CreateFromStdioStream(nullptr, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_INVALID_VALUE);
    REQUIRE(loaded == nullptr);
    REQUIRE(ris_ktxTexture2_CreateFromStdioStream(file, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, nullptr) == KTX_INVALID_VALUE);

    REQUIRE(ris_ktxTexture2_SetImageFromStdioStream(nullptr, 0, 0, 0, file, 64) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_SetImageFromStdioStream(texture, 0, 0, 0, nullptr, 64) == KTX_INVALID_VALUE);

    REQUIRE(ris_ktxTexture2_WriteToStdioStream(nullptr, file) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WriteToStdioStream(texture, nullptr) == KTX_INVALID_VALUE);

    std::fclose(file);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WriteToStream and CreateFromStream round trip through a custom ktxStream",
          "[ris_ktxTexture2_WriteToStream][ris_ktxTexture2_CreateFromStream]")
{
    ktxTexture2* texture = createTestTexture(VK_FORMAT_R8G8B8A8_UNORM, 1, 0);

    MemoryKtxStream mem;
    initMemoryStream(mem);
    REQUIRE(ris_ktxTexture2_WriteToStream(texture, &mem.stream) == KTX_SUCCESS);
    REQUIRE(mem.bytes.size() > 0);

    // Compare against the memory serialization of the same texture.
    uint8_t* ktxBytes = nullptr;
    size_t ktxSize = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(texture, &ktxBytes, &ktxSize) == KTX_SUCCESS);
    REQUIRE(mem.bytes.size() == ktxSize);
    REQUIRE(std::memcmp(mem.bytes.data(), ktxBytes, ktxSize) == 0);
    ris_ktxTexture2_FreeMemory(ktxBytes);

    mem.pos = 0;
    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromStream(&mem.stream, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    REQUIRE(loaded != nullptr);
    REQUIRE(ris_ktxTexture2_GetWidth(loaded) == 4);
    REQUIRE(ris_ktxTexture2_GetDataSize(loaded) == ris_ktxTexture2_GetDataSize(texture));
    REQUIRE(std::memcmp(ris_ktxTexture2_GetData(loaded), ris_ktxTexture2_GetData(texture),
                        ris_ktxTexture2_GetDataSize(texture)) == 0);
    ris_ktxTexture2_Destroy(loaded);

    // Null-argument handling.
    loaded = reinterpret_cast<ktxTexture2*>(1);
    REQUIRE(ris_ktxTexture2_CreateFromStream(nullptr, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_INVALID_VALUE);
    REQUIRE(loaded == nullptr);
    REQUIRE(ris_ktxTexture2_CreateFromStream(&mem.stream, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WriteToStream(nullptr, &mem.stream) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WriteToStream(texture, nullptr) == KTX_INVALID_VALUE);

    ris_ktxTexture2_Destroy(texture);
}

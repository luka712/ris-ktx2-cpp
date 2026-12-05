#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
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

    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_UNDEFINED, &info) != KTX_SUCCESS);
    REQUIRE(ris_ktxGetFormatInfo(VK_FORMAT_R8G8B8A8_UNORM, nullptr) == KTX_INVALID_VALUE);
}

// ---------------------------------------------------------------------------
// ris_ktxTexture2_GLUpload / ris_ktxErrorString
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - GLUpload rejects null arguments",
          "[ris_ktxTexture2_GLUpload]")
{
    uint32_t glTexture = 0;
    uint32_t glTarget = 0;
    uint32_t glError = 0;
    REQUIRE(ris_ktxTexture2_GLUpload(nullptr, &glTexture, &glTarget, &glError) == KTX_INVALID_VALUE);
}

TEST_CASE("ktx ai - ErrorString returns a message",
          "[ris_ktxErrorString]")
{
    const char* message = ris_ktxErrorString(KTX_INVALID_VALUE);
    REQUIRE(message != nullptr);
    REQUIRE(std::strlen(message) > 0);
}

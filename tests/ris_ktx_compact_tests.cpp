#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <cstring>
#include <vector>

static std::vector<uint8_t> fillRgba(uint32_t width, uint32_t height, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * height * 4);
    for (size_t i = 0; i < pixels.size(); i += 4)
    {
        pixels[i] = r;
        pixels[i + 1] = g;
        pixels[i + 2] = b;
        pixels[i + 3] = a;
    }
    return pixels;
}

static std::vector<uint8_t> readImage(const ktxTexture2* tex, uint32_t level, uint32_t layer, uint32_t faceSlice)
{
    size_t offset = 0;
    REQUIRE(ris_ktxTexture2_GetImageOffset(tex, level, layer, faceSlice, &offset) == KTX_SUCCESS);
    const size_t size = ris_ktxTexture2_GetImageSize(tex, level);
    const uint8_t* data = ris_ktxTexture2_GetData(tex);
    REQUIRE(data != nullptr);
    return std::vector<uint8_t>(data + offset, data + offset + size);
}

static ktxTexture2* roundTrip(const ktxTexture2* tex)
{
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(tex, &bytes, &size) == KTX_SUCCESS);
    REQUIRE(bytes != nullptr);
    REQUIRE(size > 0);

    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    ris_ktxTexture2_FreeMemory(bytes);
    REQUIRE(loaded != nullptr);
    return loaded;
}

TEST_CASE("ktx ai - ConvertCompact packs RGBA8 into R4G4B4A4, R5G6B5 and R5G5B5A1",
          "[ris_ktxTexture2_ConvertCompact]")
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 2;
    createInfo.baseHeight = 2;

    ktxTexture2* src = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
    const std::vector<uint8_t> pixels = {
        0x12, 0x34, 0x56, 0x78,
        0xff, 0x00, 0x80, 0x0f,
        0x1f, 0x2e, 0x3d, 0x4c,
        0x00, 0x00, 0x00, 0x00,
    };
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);

    // R4G4B4A4_UNORM_PACK16
    {
        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(compact != nullptr);
        REQUIRE(ris_ktxTexture2_GetVkFormat(compact) == VK_FORMAT_R4G4B4A4_UNORM_PACK16);
        REQUIRE(ris_ktxTexture2_GetElementSize(compact) == 2);
        REQUIRE(ris_ktxTexture2_GetDataSize(compact) == 8);

        const std::vector<uint8_t> expected = {0x57, 0x13, 0x80, 0xf0, 0x34, 0x12, 0x00, 0x00};
        REQUIRE(readImage(compact, 0, 0, 0) == expected);

        ktxTexture2* loaded = roundTrip(compact);
        REQUIRE(ris_ktxTexture2_GetVkFormat(loaded) == VK_FORMAT_R4G4B4A4_UNORM_PACK16);
        REQUIRE(readImage(loaded, 0, 0, 0) == expected);

        ris_ktxTexture2_Destroy(loaded);
        ris_ktxTexture2_Destroy(compact);
    }

    // Update second pixel alpha to 0xff for R5G6B5 and R5G5B5A1 checks (matches ris-ktx2-ts test vectors).
    const std::vector<uint8_t> pixels2 = {
        0x12, 0x34, 0x56, 0x78,
        0xff, 0x00, 0x80, 0xff,
        0x1f, 0x2e, 0x3d, 0x4c,
        0x00, 0x00, 0x00, 0x00,
    };
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, pixels2.data(), pixels2.size()) == KTX_SUCCESS);

    // R5G6B5_UNORM_PACK16
    {
        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R5G6B5_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(compact != nullptr);
        REQUIRE(ris_ktxTexture2_GetVkFormat(compact) == VK_FORMAT_R5G6B5_UNORM_PACK16);
        REQUIRE(ris_ktxTexture2_GetElementSize(compact) == 2);
        REQUIRE(ris_ktxTexture2_GetDataSize(compact) == 8);

        const std::vector<uint8_t> expected = {0xaa, 0x11, 0x10, 0xf8, 0x67, 0x19, 0x00, 0x00};
        REQUIRE(readImage(compact, 0, 0, 0) == expected);

        ktxTexture2* loaded = roundTrip(compact);
        REQUIRE(ris_ktxTexture2_GetVkFormat(loaded) == VK_FORMAT_R5G6B5_UNORM_PACK16);
        REQUIRE(readImage(loaded, 0, 0, 0) == expected);

        ris_ktxTexture2_Destroy(loaded);
        ris_ktxTexture2_Destroy(compact);
    }

    // R5G5B5A1_UNORM_PACK16
    {
        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R5G5B5A1_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(compact != nullptr);
        REQUIRE(ris_ktxTexture2_GetVkFormat(compact) == VK_FORMAT_R5G5B5A1_UNORM_PACK16);
        REQUIRE(ris_ktxTexture2_GetElementSize(compact) == 2);
        REQUIRE(ris_ktxTexture2_GetDataSize(compact) == 8);

        const std::vector<uint8_t> expected = {0x94, 0x11, 0x21, 0xf8, 0x4e, 0x19, 0x00, 0x00};
        REQUIRE(readImage(compact, 0, 0, 0) == expected);

        ktxTexture2* loaded = roundTrip(compact);
        REQUIRE(ris_ktxTexture2_GetVkFormat(loaded) == VK_FORMAT_R5G5B5A1_UNORM_PACK16);
        REQUIRE(readImage(loaded, 0, 0, 0) == expected);

        ris_ktxTexture2_Destroy(loaded);
        ris_ktxTexture2_Destroy(compact);
    }

    // Source texture is untouched.
    REQUIRE(ris_ktxTexture2_GetVkFormat(src) == VK_FORMAT_R8G8B8A8_UNORM);
    ris_ktxTexture2_Destroy(src);
}

TEST_CASE("ktx ai - ConvertCompact handles sRGB, mipmaps, arrays, cubemaps, 3D and KV metadata",
          "[ris_ktxTexture2_ConvertCompact]")
{
    // sRGB + mipmaps + KV metadata
    {
        ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
        createInfo.vkFormat = VK_FORMAT_R8G8B8A8_SRGB;
        createInfo.baseWidth = 4;
        createInfo.baseHeight = 4;
        createInfo.numLevels = 3;

        ktxTexture2* src = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
        auto m0 = fillRgba(4, 4, 0xff, 0x00, 0x00, 0xff);
        auto m1 = fillRgba(2, 2, 0x00, 0xff, 0x00, 0xff);
        auto m2 = fillRgba(1, 1, 0x00, 0x00, 0xff, 0xff);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, m0.data(), m0.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 1, 0, 0, m1.data(), m1.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 2, 0, 0, m2.data(), m2.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_AddKVPairString(src, "KTXorientation", "rd") == KTX_SUCCESS);

        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetNumLevels(compact) == 3);
        REQUIRE(readImage(compact, 0, 0, 0)[0] == 0x0f);
        REQUIRE(readImage(compact, 0, 0, 0)[1] == 0xf0);
        REQUIRE(readImage(compact, 1, 0, 0)[0] == 0x0f);
        REQUIRE(readImage(compact, 1, 0, 0)[1] == 0x0f);
        REQUIRE(readImage(compact, 2, 0, 0) == std::vector<uint8_t>{0xff, 0x00});

        uint32_t valueLen = 0;
        void* value = nullptr;
        REQUIRE(ris_ktxTexture2_FindValue(compact, "KTXorientation", &valueLen, &value) == KTX_SUCCESS);
        REQUIRE(std::strcmp(static_cast<const char*>(value), "rd") == 0);

        ris_ktxTexture2_Destroy(compact);
        ris_ktxTexture2_Destroy(src);
    }

    // 2D array
    {
        ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
        createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
        createInfo.baseWidth = 2;
        createInfo.baseHeight = 2;
        createInfo.numLayers = 2;
        createInfo.isArray = 1;

        ktxTexture2* src = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
        auto l0 = fillRgba(2, 2, 0xff, 0x00, 0x00, 0xff);
        auto l1 = fillRgba(2, 2, 0x00, 0x00, 0xff, 0xff);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, l0.data(), l0.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 1, 0, l1.data(), l1.size()) == KTX_SUCCESS);

        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_IsArray(compact) == 1);
        REQUIRE(ris_ktxTexture2_GetNumLayers(compact) == 2);
        auto img0 = readImage(compact, 0, 0, 0);
        auto img1 = readImage(compact, 0, 1, 0);
        REQUIRE(img0[0] == 0x0f);
        REQUIRE(img0[1] == 0xf0);
        REQUIRE(img1[0] == 0xff);
        REQUIRE(img1[1] == 0x00);

        ris_ktxTexture2_Destroy(compact);
        ris_ktxTexture2_Destroy(src);
    }

    // Cubemap
    {
        ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
        createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
        createInfo.baseWidth = 2;
        createInfo.baseHeight = 2;
        createInfo.numFaces = 6;

        ktxTexture2* src = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
        for (uint32_t face = 0; face < 6; ++face)
        {
            auto facePixels = fillRgba(2, 2, 0x00, static_cast<uint8_t>(face << 4), 0x00, 0xff);
            REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, face, facePixels.data(), facePixels.size()) == KTX_SUCCESS);
        }

        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_IsCubemap(compact) == 1);
        REQUIRE(ris_ktxTexture2_GetNumFaces(compact) == 6);
        for (uint32_t face = 0; face < 6; ++face)
        {
            auto img = readImage(compact, 0, 0, face);
            REQUIRE(img[0] == 0x0f);
            REQUIRE(img[1] == static_cast<uint8_t>(face));
        }

        ris_ktxTexture2_Destroy(compact);
        ris_ktxTexture2_Destroy(src);
    }

    // 3D texture with mipmaps
    {
        ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
        createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
        createInfo.baseWidth = 2;
        createInfo.baseHeight = 2;
        createInfo.baseDepth = 2;
        createInfo.numDimensions = 3;
        createInfo.numLevels = 2;

        ktxTexture2* src = nullptr;
        REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
        auto s0 = fillRgba(2, 2, 0xff, 0x00, 0x00, 0xff);
        auto s1 = fillRgba(2, 2, 0x00, 0xff, 0x00, 0xff);
        auto m1 = fillRgba(1, 1, 0x00, 0x00, 0xff, 0xff);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, s0.data(), s0.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 1, s1.data(), s1.size()) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 1, 0, 0, m1.data(), m1.size()) == KTX_SUCCESS);

        ktxTexture2* compact = nullptr;
        REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetNumDimensions(compact) == 3);
        REQUIRE(ris_ktxTexture2_GetDepth(compact) == 2);
        REQUIRE(readImage(compact, 0, 0, 0)[1] == 0xf0);
        REQUIRE(readImage(compact, 0, 0, 1)[1] == 0x0f);
        REQUIRE(readImage(compact, 1, 0, 0) == std::vector<uint8_t>{0xff, 0x00});

        ris_ktxTexture2_Destroy(compact);
        ris_ktxTexture2_Destroy(src);
    }
}

TEST_CASE("ktx ai - ConvertCompact validates inputs and rejects invalid textures",
          "[ris_ktxTexture2_ConvertCompact]")
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 2;
    createInfo.baseHeight = 2;

    ktxTexture2* src = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &src) == KTX_SUCCESS);
    auto pixels = fillRgba(2, 2, 0xff, 0xff, 0xff, 0xff);
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(src, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);

    ktxTexture2* out = nullptr;
    REQUIRE(ris_ktxTexture2_ConvertCompact(nullptr, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &out) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R8G8B8A8_UNORM, &out) == KTX_INVALID_VALUE);
    REQUIRE(out == nullptr);

    // Already compact texture -> KTX_INVALID_OPERATION.
    ktxTexture2* compact = nullptr;
    REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &compact) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_ConvertCompact(compact, VK_FORMAT_R5G6B5_UNORM_PACK16, &out) == KTX_INVALID_OPERATION);
    REQUIRE(out == nullptr);
    ris_ktxTexture2_Destroy(compact);

    // Non-RGBA8 source texture -> KTX_INVALID_OPERATION.
    ris_ktxTextureCreateInfo r8Info = ris_ktxTextureCreateInfo_InitDefaults();
    r8Info.vkFormat = VK_FORMAT_R8_UNORM;
    r8Info.baseWidth = 2;
    r8Info.baseHeight = 2;
    ktxTexture2* r8Tex = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&r8Info, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &r8Tex) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_ConvertCompact(r8Tex, VK_FORMAT_R5G6B5_UNORM_PACK16, &out) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(r8Tex);

    // Supercompressed texture -> KTX_INVALID_OPERATION.
    REQUIRE(ris_ktxTexture2_DeflateZstd(src, 3) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_ConvertCompact(src, VK_FORMAT_R5G6B5_UNORM_PACK16, &out) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(src);

    // Basis Universal texture needing transcoding -> KTX_INVALID_OPERATION.
    ktxTexture2* basisTex = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromNamedFile("test_files/test_basis_uastc.ktx2", KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &basisTex) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_NeedsTranscoding(basisTex) == 1);
    REQUIRE(ris_ktxTexture2_ConvertCompact(basisTex, VK_FORMAT_R4G4B4A4_UNORM_PACK16, &out) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(basisTex);
}

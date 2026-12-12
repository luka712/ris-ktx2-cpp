#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <vector>

static ktxTexture2* createTexture(uint32_t width, uint32_t height, uint32_t levels, uint32_t faces)
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = width;
    createInfo.baseHeight = height;
    createInfo.numLevels = levels;
    createInfo.numFaces = faces;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(texture != nullptr);
    for (uint32_t level = 0; level < levels; ++level)
    {
        for (uint32_t face = 0; face < faces; ++face)
        {
            std::vector<uint8_t> pixels(ris_ktxTexture2_GetImageSize(texture, level), static_cast<uint8_t>(0x40 + level));
            REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, level, 0, face, pixels.data(), pixels.size()) == KTX_SUCCESS);
        }
    }
    return texture;
}

TEST_CASE("ktx ai - GetLevelSize", "[ris_ktxTexture2_GetLevelSize]")
{
    ktxTexture2* texture = createTexture(8, 8, 4, 1);
    REQUIRE(ris_ktxTexture2_GetLevelSize(texture, 0) == 8 * 8 * 4);
    REQUIRE(ris_ktxTexture2_GetLevelSize(texture, 1) == 4 * 4 * 4);
    REQUIRE(ris_ktxTexture2_GetLevelSize(texture, 3) == 1 * 1 * 4);
    REQUIRE(ris_ktxTexture2_GetLevelSize(texture, 4) == 0);
    ris_ktxTexture2_Destroy(texture);

    // Cubemap: all 6 faces of the level.
    ktxTexture2* cube = createTexture(8, 8, 2, 6);
    REQUIRE(ris_ktxTexture2_GetLevelSize(cube, 0) == 6 * 8 * 8 * 4);
    REQUIRE(ris_ktxTexture2_GetImageSize(cube, 0) == 8 * 8 * 4);
    ris_ktxTexture2_Destroy(cube);

    REQUIRE(ris_ktxTexture2_GetLevelSize(nullptr, 0) == 0);
}

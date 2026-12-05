#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static ktxTexture2* createRgba8(uint32_t width, uint32_t height)
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = width;
    createInfo.baseHeight = height;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(texture != nullptr);

    std::vector<uint8_t> pixels(width * height * 4, 0x80);
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);
    return texture;
}

static std::string valueAsString(const void* value, uint32_t valueLen)
{
    if (value == nullptr || valueLen == 0)
    {
        return {};
    }
    const char* bytes = static_cast<const char*>(value);
    const uint32_t len = (valueLen > 0 && bytes[valueLen - 1] == '\0') ? valueLen - 1 : valueLen;
    return std::string(bytes, len);
}

TEST_CASE("ktx ai - GetDepth, GetNumDimensions, IsCompressed and GetGenerateMipmaps",
          "[ris_ktxTexture2_GetDepth][ris_ktxTexture2_GetNumDimensions][ris_ktxTexture2_IsCompressed][ris_ktxTexture2_GetGenerateMipmaps]")
{
    ktxTexture2* texture = createRgba8(4, 4);
    REQUIRE(ris_ktxTexture2_GetDepth(texture) == 1);
    REQUIRE(ris_ktxTexture2_GetNumDimensions(texture) == 2);
    REQUIRE(ris_ktxTexture2_IsCompressed(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetGenerateMipmaps(texture) == 0);
    ris_ktxTexture2_Destroy(texture);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;
    createInfo.baseDepth = 4;
    createInfo.numDimensions = 3;
    createInfo.generateMipmaps = 1;
    ktxTexture2* volume = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &volume) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetDepth(volume) == 4);
    REQUIRE(ris_ktxTexture2_GetNumDimensions(volume) == 3);
    REQUIRE(ris_ktxTexture2_GetGenerateMipmaps(volume) == 1);
    REQUIRE(ris_ktxTexture2_IsCompressed(volume) == 0);
    ris_ktxTexture2_Destroy(volume);

    ktxTexture2* toCompress = createRgba8(4, 4);
    REQUIRE(ris_ktxTexture2_CompressBasis(toCompress, 128) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_IsCompressed(toCompress) == 1);
    ris_ktxTexture2_Destroy(toCompress);

    REQUIRE(ris_ktxTexture2_GetDepth(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetNumDimensions(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_IsCompressed(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetGenerateMipmaps(nullptr) == 0);
}

TEST_CASE("ktx ai - DFD accessors report an RGBA8 basic descriptor",
          "[ris_ktxTexture2_GetPrimaries_e][ris_ktxTexture2_GetPremultipliedAlpha][ris_ktxTexture2_GetNumComponents][ris_ktxTexture2_GetComponentInfo][ris_ktxTexture2_GetDfd][ris_ktxTexture2_GetDfdSize]")
{
    ktxTexture2* texture = createRgba8(4, 4);

    REQUIRE(ris_ktxTexture2_GetPrimaries_e(texture) == KHR_DF_PRIMARIES_BT709);
    REQUIRE(ris_ktxTexture2_GetPremultipliedAlpha(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetNumComponents(texture) == 4);

    uint32_t numComponents = 0;
    uint32_t componentByteLength = 0;
    REQUIRE(ris_ktxTexture2_GetComponentInfo(texture, &numComponents, &componentByteLength) == KTX_SUCCESS);
    REQUIRE(numComponents == 4);
    REQUIRE(componentByteLength == 1);
    REQUIRE(ris_ktxTexture2_GetComponentInfo(texture, nullptr, nullptr) == KTX_SUCCESS);

    uint32_t* dfd = ris_ktxTexture2_GetDfd(texture);
    REQUIRE(dfd != nullptr);
    const uint32_t dfdSize = ris_ktxTexture2_GetDfdSize(texture);
    REQUIRE(dfdSize == dfd[0]);
    REQUIRE(dfdSize >= 28);

    ris_ktxTexture2_Destroy(texture);

    REQUIRE(ris_ktxTexture2_GetPrimaries_e(nullptr) == KHR_DF_PRIMARIES_UNSPECIFIED);
    REQUIRE(ris_ktxTexture2_GetPremultipliedAlpha(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetNumComponents(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetComponentInfo(nullptr, &numComponents, &componentByteLength) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_GetDfd(nullptr) == nullptr);
    REQUIRE(ris_ktxTexture2_GetDfdSize(nullptr) == 0);
}

TEST_CASE("ktx ai - AddKVPair, FindValue, GetKVPair, DeleteKVPair and write/load round trip",
          "[ris_ktxTexture2_AddKVPair][ris_ktxTexture2_AddKVPairString][ris_ktxTexture2_FindValue][ris_ktxTexture2_GetKVPair][ris_ktxTexture2_GetKVPairCount][ris_ktxTexture2_DeleteKVPair][ris_ktxTexture2_GetKVData][ris_ktxTexture2_GetOrientation]")
{
    ktxTexture2* texture = createRgba8(8, 8);

    REQUIRE(ris_ktxTexture2_GetKVPairCount(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetKVData(texture) == nullptr);
    REQUIRE(ris_ktxTexture2_GetKVDataLen(texture) == 0);

    REQUIRE(ris_ktxTexture2_AddKVPairString(texture, "KTXwriter", "ris-ktx2-cpp") == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_AddKVPairString(texture, "KTXorientation", "rd") == KTX_SUCCESS);
    const uint8_t custom[] = { 0x01, 0x02, 0x03, 0x04 };
    REQUIRE(ris_ktxTexture2_AddKVPair(texture, "MyApp.customData", sizeof(custom), custom) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetKVPairCount(texture) == 3);

    uint32_t valueLen = 0;
    void* value = nullptr;
    REQUIRE(ris_ktxTexture2_FindValue(texture, "KTXwriter", &valueLen, &value) == KTX_SUCCESS);
    REQUIRE(valueAsString(value, valueLen) == "ris-ktx2-cpp");

    REQUIRE(ris_ktxTexture2_FindValue(texture, "missing", &valueLen, &value) == KTX_NOT_FOUND);

    std::map<std::string, std::string> enumerated;
    const uint32_t count = ris_ktxTexture2_GetKVPairCount(texture);
    for (uint32_t i = 0; i < count; ++i)
    {
        const char* key = nullptr;
        uint32_t keyLen = 0;
        const void* pairValue = nullptr;
        uint32_t pairValueLen = 0;
        REQUIRE(ris_ktxTexture2_GetKVPair(texture, i, &key, &keyLen, &pairValue, &pairValueLen) == KTX_SUCCESS);
        REQUIRE(key != nullptr);
        REQUIRE(keyLen == std::strlen(key) + 1);
        enumerated.emplace(key, valueAsString(pairValue, pairValueLen));
    }
    REQUIRE(enumerated["KTXwriter"] == "ris-ktx2-cpp");
    REQUIRE(enumerated["KTXorientation"] == "rd");
    REQUIRE(ris_ktxTexture2_GetKVPair(texture, count, nullptr, nullptr, nullptr, nullptr) == KTX_INVALID_VALUE);

    REQUIRE(ris_ktxTexture2_DeleteKVPair(texture, "MyApp.customData") == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetKVPairCount(texture) == 2);
    REQUIRE(ris_ktxTexture2_FindValue(texture, "MyApp.customData", &valueLen, &value) == KTX_NOT_FOUND);
    // Deleting a missing key is a no-op.
    REQUIRE(ris_ktxTexture2_DeleteKVPair(texture, "MyApp.customData") == KTX_SUCCESS);

    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(texture, &bytes, &size) == KTX_SUCCESS);
    ris_ktxTexture2_Destroy(texture);

    ktxTexture2* loaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes, size, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &loaded) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetKVData(loaded) == nullptr);
    REQUIRE(ris_ktxTexture2_GetKVDataLen(loaded) == 0);
    REQUIRE(ris_ktxTexture2_FindValue(loaded, "KTXwriter", &valueLen, &value) == KTX_SUCCESS);
    // libktx appends its own version to KTXwriter when writing the file.
    REQUIRE(valueAsString(value, valueLen).find("ris-ktx2-cpp") != std::string::npos);
    REQUIRE(ris_ktxTexture2_FindValue(loaded, "KTXorientation", &valueLen, &value) == KTX_SUCCESS);
    REQUIRE(valueAsString(value, valueLen) == "rd");

    ktxOrientationX orientX = static_cast<ktxOrientationX>(0);
    ktxOrientationY orientY = static_cast<ktxOrientationY>(0);
    ktxOrientationZ orientZ = static_cast<ktxOrientationZ>(0);
    REQUIRE(ris_ktxTexture2_GetOrientation(loaded, &orientX, &orientY, &orientZ) == KTX_SUCCESS);
    REQUIRE(orientX == KTX_ORIENT_X_RIGHT);
    REQUIRE(orientY == KTX_ORIENT_Y_DOWN);

    ktxTexture2* rawLoaded = nullptr;
    REQUIRE(ris_ktxTexture2_CreateFromMemory(
                bytes,
                size,
                KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT | KTX_TEXTURE_CREATE_RAW_KVDATA_BIT,
                &rawLoaded) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetKVData(rawLoaded) != nullptr);
    REQUIRE(ris_ktxTexture2_GetKVDataLen(rawLoaded) > 0);
    const uint32_t rawLen = ris_ktxTexture2_GetKVDataLen(rawLoaded);
    REQUIRE(std::memchr(ris_ktxTexture2_GetKVData(rawLoaded), 'K', rawLen) != nullptr);

    ris_ktxTexture2_Destroy(rawLoaded);
    ris_ktxTexture2_Destroy(loaded);
    ris_ktxTexture2_FreeMemory(bytes);
}

TEST_CASE("ktx ai - key-value helpers reject null arguments",
          "[ris_ktxTexture2_AddKVPair][ris_ktxTexture2_AddKVPairString][ris_ktxTexture2_DeleteKVPair][ris_ktxTexture2_FindValue][ris_ktxTexture2_GetKVPair][ris_ktxTexture2_GetOrientation]")
{
    ktxTexture2* texture = createRgba8(4, 4);
    uint32_t valueLen = 0;
    void* value = nullptr;

    REQUIRE(ris_ktxTexture2_AddKVPair(nullptr, "key", 0, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_AddKVPair(texture, nullptr, 0, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_AddKVPairString(nullptr, "key", "value") == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_AddKVPairString(texture, "key", nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_DeleteKVPair(nullptr, "key") == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_DeleteKVPair(texture, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_FindValue(nullptr, "key", &valueLen, &value) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_FindValue(texture, "key", nullptr, &value) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_GetKVPairCount(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetKVPair(nullptr, 0, nullptr, nullptr, nullptr, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_GetKVData(nullptr) == nullptr);
    REQUIRE(ris_ktxTexture2_GetKVDataLen(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetOrientation(nullptr, nullptr, nullptr, nullptr) == KTX_INVALID_VALUE);

    ris_ktxTexture2_Destroy(texture);
}

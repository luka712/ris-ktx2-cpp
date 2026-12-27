#include <catch2/catch_test_macros.hpp>
#include <ris_ktx.hpp>
#include <ris_ktxWGPU.hpp>
#include <algorithm>
#include <cstring>
#include <vector>

// No GPU in the tests: a fake WebGPU implementation records what ris_ktxTexture2_WGPUUpload() asks for.
static int s_fakeObject = 0;
static WGPUTextureDescriptor s_createdDescriptor = {};
static WGPUTextureViewDimension s_bindingViewDimension = WGPUTextureViewDimension_Undefined;
static std::vector<WGPUTexelCopyTextureInfo> s_writeDestinations;
static std::vector<WGPUTexelCopyBufferLayout> s_writeLayouts;
static std::vector<WGPUExtent3D> s_writeSizes;
static std::vector<size_t> s_writeDataSizes;
static std::vector<int> s_writeFirstBytes;

static WGPUTexture fakeDeviceCreateTexture(WGPUDevice, const WGPUTextureDescriptor* descriptor)
{
    s_createdDescriptor = *descriptor;
    s_bindingViewDimension = WGPUTextureViewDimension_Undefined;
    // Copy the view dimension out of the chained struct: it lives on the caller's stack.
    if (descriptor->nextInChain != nullptr && descriptor->nextInChain->sType == WGPUSType_TextureBindingViewDimension)
        s_bindingViewDimension = reinterpret_cast<const WGPUTextureBindingViewDimension*>(descriptor->nextInChain)->textureBindingViewDimension;
    return reinterpret_cast<WGPUTexture>(&s_fakeObject);
}

static void fakeQueueWriteTexture(WGPUQueue, const WGPUTexelCopyTextureInfo* destination, const void* data, size_t dataSize,
                                  const WGPUTexelCopyBufferLayout* dataLayout, const WGPUExtent3D* writeSize)
{
    s_writeDestinations.push_back(*destination);
    s_writeLayouts.push_back(*dataLayout);
    s_writeSizes.push_back(*writeSize);
    s_writeDataSizes.push_back(dataSize);
    s_writeFirstBytes.push_back(dataSize > 0 ? static_cast<const uint8_t*>(data)[0] : -1);
}

static WGPUProc fakeGetProcAddress(WGPUStringView procName)
{
    if (std::strcmp(procName.data, "wgpuDeviceCreateTexture") == 0) return reinterpret_cast<WGPUProc>(&fakeDeviceCreateTexture);
    if (std::strcmp(procName.data, "wgpuQueueWriteTexture") == 0) return reinterpret_cast<WGPUProc>(&fakeQueueWriteTexture);
    return nullptr;
}

static WGPUProc emptyGetProcAddress(WGPUStringView)
{
    return nullptr;
}

static void resetFake()
{
    s_createdDescriptor = {};
    s_bindingViewDimension = WGPUTextureViewDimension_Undefined;
    s_writeDestinations.clear();
    s_writeLayouts.clear();
    s_writeSizes.clear();
    s_writeDataSizes.clear();
    s_writeFirstBytes.clear();
}

static ktxTexture2* createTexture(VkFormat vkFormat, uint32_t width, uint32_t height, uint32_t numLevels, uint32_t numLayers)
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = vkFormat;
    createInfo.baseWidth = width;
    createInfo.baseHeight = height;
    createInfo.numLevels = numLevels;
    createInfo.numLayers = numLayers;
    createInfo.isArray = numLayers > 1 ? 1 : 0;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(texture != nullptr);
    return texture;
}

static WGPUDevice fakeDevice() { return reinterpret_cast<WGPUDevice>(&s_fakeObject); }
static WGPUQueue fakeQueue() { return reinterpret_cast<WGPUQueue>(&s_fakeObject); }

TEST_CASE("ktx ai - GetWGPUTextureFormat maps Vulkan formats",
          "[ris_ktxGetWGPUTextureFormat]")
{
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8_UNORM) == WGPUTextureFormat_R8Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8_SNORM) == WGPUTextureFormat_R8Snorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8_UINT) == WGPUTextureFormat_R8Uint);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8_SINT) == WGPUTextureFormat_R8Sint);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8_UNORM) == WGPUTextureFormat_RG8Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8_SNORM) == WGPUTextureFormat_RG8Snorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8_UINT) == WGPUTextureFormat_RG8Uint);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8_SINT) == WGPUTextureFormat_RG8Sint);

    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8B8A8_UNORM) == WGPUTextureFormat_RGBA8Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8B8A8_SRGB) == WGPUTextureFormat_RGBA8UnormSrgb);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK) == WGPUTextureFormat_BC1RGBAUnorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_BC3_SRGB_BLOCK) == WGPUTextureFormat_BC3RGBAUnormSrgb);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_BC7_UNORM_BLOCK) == WGPUTextureFormat_BC7RGBAUnorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK) == WGPUTextureFormat_ETC2RGBA8UnormSrgb);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_EAC_R11G11_SNORM_BLOCK) == WGPUTextureFormat_EACRG11Snorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_ASTC_4x4_UNORM_BLOCK) == WGPUTextureFormat_ASTC4x4Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_ASTC_12x12_SRGB_BLOCK) == WGPUTextureFormat_ASTC12x12UnormSrgb);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_B8G8R8A8_UNORM) == WGPUTextureFormat_BGRA8Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_B8G8R8A8_SRGB) == WGPUTextureFormat_BGRA8UnormSrgb);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_A8B8G8R8_UNORM_PACK32) == WGPUTextureFormat_RGBA8Unorm);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_A8B8G8R8_SRGB_PACK32) == WGPUTextureFormat_RGBA8UnormSrgb);

    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_UNDEFINED) == WGPUTextureFormat_Undefined);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_R8G8B8_UNORM) == WGPUTextureFormat_Undefined);
    REQUIRE(ris_ktxGetWGPUTextureFormat(VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK) == WGPUTextureFormat_Undefined);
}

TEST_CASE("ktx ai - LoadWGPU rejects a null getter and missing functions",
          "[ris_ktxLoadWGPU]")
{
    REQUIRE(ris_ktxLoadWGPU(nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxLoadWGPU(&emptyGetProcAddress) == KTX_NOT_FOUND);

    // Nothing is loaded after a failed load.
    ktxTexture2* texture = createTexture(VK_FORMAT_R8G8B8A8_UNORM, 4, 4, 1, 1);
    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_INVALID_OPERATION);
    REQUIRE(wgpuTexture == nullptr);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload rejects null arguments",
          "[ris_ktxTexture2_WGPUUpload]")
{
    ktxTexture2* texture = createTexture(VK_FORMAT_R8G8B8A8_UNORM, 4, 4, 1, 1);
    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(nullptr, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, nullptr, fakeQueue(), 0, &wgpuTexture) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), nullptr, 0, &wgpuTexture) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, nullptr) == KTX_INVALID_VALUE);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload creates a 2D array texture and writes every level",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    ktxTexture2* texture = createTexture(VK_FORMAT_R8G8B8A8_SRGB, 8, 4, 3, 2);
    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_SUCCESS);
    REQUIRE(wgpuTexture == reinterpret_cast<WGPUTexture>(&s_fakeObject));

    REQUIRE(s_createdDescriptor.usage == (WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst));
    REQUIRE(s_createdDescriptor.dimension == WGPUTextureDimension_2D);
    REQUIRE(s_createdDescriptor.format == WGPUTextureFormat_RGBA8UnormSrgb);
    REQUIRE(s_createdDescriptor.size.width == 8);
    REQUIRE(s_createdDescriptor.size.height == 4);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 2);
    REQUIRE(s_createdDescriptor.mipLevelCount == 3);
    REQUIRE(s_createdDescriptor.sampleCount == 1);

    REQUIRE(s_writeSizes.size() == 3);
    // Level 2 is 2x1 texels, 2 layers.
    REQUIRE(s_writeDestinations[2].mipLevel == 2);
    REQUIRE(s_writeLayouts[2].bytesPerRow == 2 * 4);
    REQUIRE(s_writeLayouts[2].rowsPerImage == 1);
    REQUIRE(s_writeSizes[2].width == 2);
    REQUIRE(s_writeSizes[2].height == 1);
    REQUIRE(s_writeSizes[2].depthOrArrayLayers == 2);
    REQUIRE(s_writeDataSizes[2] == 2 * 1 * 4 * 2);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload writes block-compressed levels in whole blocks",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    // 8x8 BC7 with 4 levels: 8x8, 4x4, 2x2 and 1x1, the last two still one 4x4 block.
    ktxTexture2* texture = createTexture(VK_FORMAT_BC7_UNORM_BLOCK, 8, 8, 4, 1);
    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), WGPUTextureUsage_CopySrc, &wgpuTexture) == KTX_SUCCESS);

    REQUIRE(s_createdDescriptor.usage == (WGPUTextureUsage_CopySrc | WGPUTextureUsage_CopyDst));
    REQUIRE(s_createdDescriptor.format == WGPUTextureFormat_BC7RGBAUnorm);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 1);
    REQUIRE(s_writeSizes.size() == 4);
    REQUIRE(s_writeLayouts[0].bytesPerRow == 2 * 16);
    REQUIRE(s_writeLayouts[0].rowsPerImage == 2);
    REQUIRE(s_writeDataSizes[0] == 4 * 16);
    REQUIRE(s_writeLayouts[3].bytesPerRow == 16);
    REQUIRE(s_writeLayouts[3].rowsPerImage == 1);
    REQUIRE(s_writeSizes[3].width == 4);
    REQUIRE(s_writeSizes[3].height == 4);
    REQUIRE(s_writeDataSizes[3] == 16);
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload rejects textures WebGPU cannot take",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    WGPUTexture wgpuTexture = nullptr;

    // No WebGPU equivalent.
    ktxTexture2* rgb = createTexture(VK_FORMAT_R8G8B8_UNORM, 4, 4, 1, 1);
    REQUIRE(ris_ktxTexture2_WGPUUpload(rgb, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_UNSUPPORTED_TEXTURE_TYPE);
    ris_ktxTexture2_Destroy(rgb);

    // Size is not a multiple of the 4x4 block.
    ktxTexture2* bc7 = createTexture(VK_FORMAT_BC7_UNORM_BLOCK, 6, 6, 1, 1);
    REQUIRE(ris_ktxTexture2_WGPUUpload(bc7, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(bc7);

    // Zstd supercompressed data must be inflated first.
    ktxTexture2* zstd = createTexture(VK_FORMAT_R8G8B8A8_UNORM, 4, 4, 1, 1);
    REQUIRE(ris_ktxTexture2_DeflateZstd(zstd, 3) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_WGPUUpload(zstd, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(zstd);

    REQUIRE(wgpuTexture == nullptr);
}

TEST_CASE("ktx ai - WGPUUpload creates a cube texture and writes every face of every level",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;
    createInfo.numLevels = 2;
    createInfo.numFaces = 6;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_IsCubemap(texture) == 1);
    REQUIRE(ris_ktxTexture2_GetNumFaces(texture) == 6);

    // Distinct bytes per face and level, so the upload offset can be checked.
    for (uint32_t level = 0; level < 2; ++level)
    {
        uint32_t width = 8u >> level;
        std::vector<uint8_t> pixels(width * width * 4, 0);
        for (uint32_t face = 0; face < 6; ++face)
        {
            std::memset(pixels.data(), static_cast<int>(0x10 * (level + 1) + face), pixels.size());
            REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, level, 0, face, pixels.data(), pixels.size()) == KTX_SUCCESS);
        }
    }

    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_SUCCESS);
    REQUIRE(s_createdDescriptor.dimension == WGPUTextureDimension_2D);
    REQUIRE(s_createdDescriptor.size.width == 8);
    REQUIRE(s_createdDescriptor.size.height == 8);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 6);
    REQUIRE(s_createdDescriptor.mipLevelCount == 2);
    REQUIRE(s_bindingViewDimension == WGPUTextureViewDimension_Cube);

    REQUIRE(s_writeSizes.size() == 12); // 2 levels * 6 faces
    REQUIRE(s_writeDestinations[0].mipLevel == 0);
    REQUIRE(s_writeDestinations[0].origin.z == 0);
    REQUIRE(s_writeDestinations[5].origin.z == 5);
    REQUIRE(s_writeSizes[0].width == 8);
    REQUIRE(s_writeSizes[0].height == 8);
    REQUIRE(s_writeSizes[0].depthOrArrayLayers == 1);
    REQUIRE(s_writeDataSizes[0] == 8 * 8 * 4);
    REQUIRE(s_writeDestinations[6].mipLevel == 1);
    REQUIRE(s_writeDestinations[6].origin.z == 0);
    REQUIRE(s_writeDestinations[11].origin.z == 5);
    REQUIRE(s_writeSizes[11].width == 4);
    REQUIRE(s_writeSizes[11].height == 4);
    REQUIRE(s_writeSizes[11].depthOrArrayLayers == 1);
    REQUIRE(s_writeDataSizes[11] == 4 * 4 * 4);

    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload creates a 1D texture",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 1;
    createInfo.baseDepth = 1;
    createInfo.numDimensions = 1;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetNumDimensions(texture) == 1);
    std::vector<uint8_t> pixels(8 * 4);
    for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = static_cast<uint8_t>(i + 1);
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);

    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_SUCCESS);
    REQUIRE(s_createdDescriptor.dimension == WGPUTextureDimension_1D);
    REQUIRE(s_createdDescriptor.size.width == 8);
    REQUIRE(s_createdDescriptor.size.height == 1);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 1);
    REQUIRE(s_createdDescriptor.mipLevelCount == 1);
    REQUIRE(s_bindingViewDimension == WGPUTextureViewDimension_Undefined);

    REQUIRE(s_writeSizes.size() == 1);
    REQUIRE(s_writeDestinations[0].mipLevel == 0);
    REQUIRE(s_writeDestinations[0].origin.z == 0);
    REQUIRE(s_writeLayouts[0].bytesPerRow == 8 * 4);
    REQUIRE(s_writeLayouts[0].rowsPerImage == 1);
    REQUIRE(s_writeSizes[0].width == 8);
    REQUIRE(s_writeSizes[0].height == 1);
    REQUIRE(s_writeSizes[0].depthOrArrayLayers == 1);
    REQUIRE(s_writeDataSizes[0] == 8 * 4);
    REQUIRE(s_writeFirstBytes[0] == 1);
    ris_ktxTexture2_Destroy(texture);

    // WebGPU has no 1D mipmaps, 1D arrays or compressed 1D textures.
    resetFake();
    createInfo.numLevels = 3;
    ktxTexture2* mipped = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &mipped) == KTX_SUCCESS);
    wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(mipped, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_UNSUPPORTED_TEXTURE_TYPE);
    REQUIRE(wgpuTexture == nullptr);
    ris_ktxTexture2_Destroy(mipped);

    createInfo.numLevels = 1;
    createInfo.vkFormat = VK_FORMAT_BC7_UNORM_BLOCK;
    ktxTexture2* compressed = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &compressed) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_WGPUUpload(compressed, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_UNSUPPORTED_TEXTURE_TYPE);
    ris_ktxTexture2_Destroy(compressed);
    REQUIRE(s_writeSizes.empty());
}

TEST_CASE("ktx ai - WGPUUpload creates a 3D texture and writes every depth slice of every level",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    // 8x4x5 with 4 levels: depths 5, 2, 1, 1.
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 4;
    createInfo.baseDepth = 5;
    createInfo.numDimensions = 3;
    createInfo.numLevels = 4;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_GetNumDimensions(texture) == 3);
    REQUIRE(ris_ktxTexture2_GetDepth(texture) == 5);

    const uint32_t depths[4] = {5, 2, 1, 1};
    for (uint32_t level = 0; level < 4; ++level)
    {
        uint32_t width = std::max(1u, 8u >> level);
        uint32_t height = std::max(1u, 4u >> level);
        std::vector<uint8_t> pixels(width * height * 4, 0);
        for (uint32_t z = 0; z < depths[level]; ++z)
        {
            std::memset(pixels.data(), static_cast<int>(0x10 * (level + 1) + z), pixels.size());
            REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, level, 0, z, pixels.data(), pixels.size()) == KTX_SUCCESS);
        }
    }

    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_SUCCESS);
    REQUIRE(s_createdDescriptor.dimension == WGPUTextureDimension_3D);
    REQUIRE(s_createdDescriptor.size.width == 8);
    REQUIRE(s_createdDescriptor.size.height == 4);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 5);
    REQUIRE(s_createdDescriptor.mipLevelCount == 4);

    REQUIRE(s_writeSizes.size() == 5 + 2 + 1 + 1);
    size_t write = 0;
    for (uint32_t level = 0; level < 4; ++level)
    {
        uint32_t width = std::max(1u, 8u >> level);
        uint32_t height = std::max(1u, 4u >> level);
        for (uint32_t z = 0; z < depths[level]; ++z, ++write)
        {
            REQUIRE(s_writeDestinations[write].mipLevel == level);
            REQUIRE(s_writeDestinations[write].origin.z == z);
            REQUIRE(s_writeLayouts[write].bytesPerRow == width * 4);
            REQUIRE(s_writeLayouts[write].rowsPerImage == height);
            REQUIRE(s_writeSizes[write].width == width);
            REQUIRE(s_writeSizes[write].height == height);
            REQUIRE(s_writeSizes[write].depthOrArrayLayers == 1);
            REQUIRE(s_writeDataSizes[write] == width * height * 4);
            REQUIRE(s_writeFirstBytes[write] == 0x10 * (level + 1) + z);
        }
    }
    ris_ktxTexture2_Destroy(texture);
}

TEST_CASE("ktx ai - WGPUUpload creates a cube array texture and writes every face of every layer",
          "[ris_ktxTexture2_WGPUUpload]")
{
    REQUIRE(ris_ktxLoadWGPU(&fakeGetProcAddress) == KTX_SUCCESS);
    resetFake();

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;
    createInfo.numLevels = 2;
    createInfo.numFaces = 6;
    createInfo.numLayers = 2;
    createInfo.isArray = 1;

    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_IsCubemap(texture) == 1);
    REQUIRE(ris_ktxTexture2_IsArray(texture) == 1);

    for (uint32_t level = 0; level < 2; ++level)
    {
        uint32_t width = 8u >> level;
        std::vector<uint8_t> pixels(width * width * 4, 0);
        for (uint32_t layer = 0; layer < 2; ++layer)
        {
            for (uint32_t face = 0; face < 6; ++face)
            {
                std::memset(pixels.data(), static_cast<int>(0x40 * (level + 1) + layer * 6 + face), pixels.size());
                REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, level, layer, face, pixels.data(), pixels.size()) == KTX_SUCCESS);
            }
        }
    }

    WGPUTexture wgpuTexture = nullptr;
    REQUIRE(ris_ktxTexture2_WGPUUpload(texture, fakeDevice(), fakeQueue(), 0, &wgpuTexture) == KTX_SUCCESS);
    REQUIRE(s_createdDescriptor.dimension == WGPUTextureDimension_2D);
    REQUIRE(s_createdDescriptor.size.width == 8);
    REQUIRE(s_createdDescriptor.size.height == 8);
    REQUIRE(s_createdDescriptor.size.depthOrArrayLayers == 12);
    REQUIRE(s_createdDescriptor.mipLevelCount == 2);
    REQUIRE(s_bindingViewDimension == WGPUTextureViewDimension_CubeArray);

    REQUIRE(s_writeSizes.size() == 2 * 2 * 6);
    size_t write = 0;
    for (uint32_t level = 0; level < 2; ++level)
    {
        uint32_t width = 8u >> level;
        for (uint32_t layer = 0; layer < 2; ++layer)
        {
            for (uint32_t face = 0; face < 6; ++face, ++write)
            {
                REQUIRE(s_writeDestinations[write].mipLevel == level);
                REQUIRE(s_writeDestinations[write].origin.z == layer * 6 + face);
                REQUIRE(s_writeSizes[write].width == width);
                REQUIRE(s_writeSizes[write].height == width);
                REQUIRE(s_writeSizes[write].depthOrArrayLayers == 1);
                REQUIRE(s_writeDataSizes[write] == width * width * 4);
                REQUIRE(s_writeFirstBytes[write] == 0x40 * (level + 1) + layer * 6 + face);
            }
        }
    }
    ris_ktxTexture2_Destroy(texture);
}


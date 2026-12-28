#include <catch2/catch_test_macros.hpp>
#include <ris-ktx2/ris_ktx2.hpp>
#include <ris_ktx.hpp>
#include <ris_ktxBasisParams.hpp>
#include <ris_ktxTextureCreateInfo.hpp>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace
{

struct IterRecord
{
    int mip_level;
    int face;
    int width;
    int height;
    int depth;
    std::uint64_t face_lod_size;
    bool pixels_match;
};

struct IterLog
{
    std::vector<IterRecord> records;
    const ktxTexture2* texture = nullptr;
    int stop_after = -1;
};

KTX_error_code recordIteration(int mip_level, int face, int width, int height, int depth,
                               ktx_uint64_t face_lod_size, void* pixels, void* userdata)
{
    IterLog* log = static_cast<IterLog*>(userdata);
    bool match = false;
    if (log->texture != nullptr && pixels != nullptr)
    {
        size_t offset = 0;
        if (ris_ktxTexture2_GetImageOffset(log->texture, static_cast<uint32_t>(mip_level), 0,
                                           static_cast<uint32_t>(face), &offset) == KTX_SUCCESS)
        {
            match = pixels == static_cast<const void*>(ris_ktxTexture2_GetData(log->texture) + offset);
        }
    }
    else if (pixels != nullptr)
    {
        match = true;
    }
    log->records.push_back({mip_level, face, width, height, depth, face_lod_size, match});
    if (log->stop_after >= 0 && static_cast<int>(log->records.size()) >= log->stop_after)
    {
        return KTX_INVALID_OPERATION;
    }
    return KTX_SUCCESS;
}

ktxTexture2* makeMipTexture(uint32_t num_levels, uint32_t num_faces, bool deflate)
{
    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;
    createInfo.numLevels = num_levels;
    createInfo.numFaces = num_faces;
    ktxTexture2* texture = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &texture) == KTX_SUCCESS);
    for (uint32_t level = 0; level < num_levels; ++level)
    {
        const uint32_t size = 8u >> level;
        for (uint32_t face = 0; face < num_faces; ++face)
        {
            std::vector<uint8_t> pixels(size * size * 4, static_cast<uint8_t>(level * 16 + face + 1));
            REQUIRE(ris_ktxTexture2_SetImageFromMemory(texture, level, 0, face, pixels.data(), pixels.size()) == KTX_SUCCESS);
        }
    }
    if (deflate)
    {
        REQUIRE(ris_ktxTexture2_DeflateZstd(texture, 3) == KTX_SUCCESS);
    }
    return texture;
}

std::vector<uint8_t> writeTexture(ktxTexture2* texture)
{
    uint8_t* bytes = nullptr;
    size_t size = 0;
    REQUIRE(ris_ktxTexture2_WriteToMemory(texture, &bytes, &size) == KTX_SUCCESS);
    std::vector<uint8_t> out(bytes, bytes + size);
    ris_ktxTexture2_FreeMemory(bytes);
    return out;
}

}  // namespace

// ---------------------------------------------------------------------------
// C API
// ---------------------------------------------------------------------------

TEST_CASE("ktx ai - SupercompressionSchemeString and TranscodeFormatString",
          "[ris_ktxSupercompressionSchemeString][ris_ktxTranscodeFormatString]")
{
    REQUIRE(std::string(ris_ktxSupercompressionSchemeString(KTX_SS_NONE)) == ktxSupercompressionSchemeString(KTX_SS_NONE));
    REQUIRE(std::string(ris_ktxSupercompressionSchemeString(KTX_SS_BASIS_LZ)) == ktxSupercompressionSchemeString(KTX_SS_BASIS_LZ));
    REQUIRE(std::string(ris_ktxSupercompressionSchemeString(KTX_SS_ZSTD)) == ktxSupercompressionSchemeString(KTX_SS_ZSTD));
    REQUIRE(std::string(ris_ktxSupercompressionSchemeString(KTX_SS_ZLIB)) == ktxSupercompressionSchemeString(KTX_SS_ZLIB));
    REQUIRE(std::strlen(ris_ktxSupercompressionSchemeString(KTX_SS_ZSTD)) > 0);

    REQUIRE(std::string(ris_ktxTranscodeFormatString(KTX_TTF_RGBA32)) == ktxTranscodeFormatString(KTX_TTF_RGBA32));
    REQUIRE(std::string(ris_ktxTranscodeFormatString(KTX_TTF_BC7_RGBA)) == ktxTranscodeFormatString(KTX_TTF_BC7_RGBA));
    REQUIRE(std::string(ris_ktxTranscodeFormatString(KTX_TTF_ASTC_4x4_RGBA)) == ktxTranscodeFormatString(KTX_TTF_ASTC_4x4_RGBA));
    REQUIRE(std::strlen(ris_ktxTranscodeFormatString(KTX_TTF_ETC1_RGB)) > 0);
}

TEST_CASE("ktx ai - IterateLevels and IterateLevelFaces",
          "[ris_ktxTexture2_IterateLevels][ris_ktxTexture2_IterateLevelFaces]")
{
    ktxTexture2* texture = makeMipTexture(4, 1, false);

    IterLog levels;
    levels.texture = texture;
    REQUIRE(ris_ktxTexture2_IterateLevels(texture, recordIteration, &levels) == KTX_SUCCESS);
    REQUIRE(levels.records.size() == 4);
    // IterateLevels walks from the smallest mip level to the base level.
    for (size_t i = 0; i < levels.records.size(); ++i)
    {
        const int level = 3 - static_cast<int>(i);
        REQUIRE(levels.records[i].mip_level == level);
        REQUIRE(levels.records[i].face == 0);
        REQUIRE(levels.records[i].width == (8 >> level));
        REQUIRE(levels.records[i].height == (8 >> level));
        REQUIRE(levels.records[i].depth == 1);
        REQUIRE(levels.records[i].face_lod_size == ris_ktxTexture2_GetLevelSize(texture, static_cast<uint32_t>(level)));
        REQUIRE(levels.records[i].pixels_match);
    }

    IterLog faces;
    faces.texture = texture;
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(texture, recordIteration, &faces) == KTX_SUCCESS);
    REQUIRE(faces.records.size() == 4);
    REQUIRE(faces.records[0].mip_level == 0);
    REQUIRE(faces.records[3].mip_level == 3);

    // Early stop returns the callback's error.
    IterLog stop;
    stop.texture = texture;
    stop.stop_after = 2;
    REQUIRE(ris_ktxTexture2_IterateLevels(texture, recordIteration, &stop) == KTX_INVALID_OPERATION);
    REQUIRE(stop.records.size() == 2);
    // libktx's IterateLevelFaces only breaks out of the inner face loop when the callback
    // returns an error, so for a non-cubemap every level is still visited and the last
    // callback result is returned.
    IterLog stopFaces;
    stopFaces.stop_after = 1;
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(texture, recordIteration, &stopFaces) == KTX_INVALID_OPERATION);
    REQUIRE(stopFaces.records.size() == 4);

    // Null arguments.
    REQUIRE(ris_ktxTexture2_IterateLevels(nullptr, recordIteration, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_IterateLevels(texture, nullptr, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(nullptr, recordIteration, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(texture, nullptr, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_IterateLoadLevelFaces(nullptr, recordIteration, nullptr) == KTX_INVALID_VALUE);
    REQUIRE(ris_ktxTexture2_IterateLoadLevelFaces(texture, nullptr, nullptr) == KTX_INVALID_VALUE);
    ris_ktxTexture2_Destroy(texture);

    // Non-array cubemap: IterateLevelFaces visits each face, IterateLevels visits each level once.
    ktxTexture2* cube = makeMipTexture(2, 6, false);
    IterLog cubeFaces;
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(cube, recordIteration, &cubeFaces) == KTX_SUCCESS);
    REQUIRE(cubeFaces.records.size() == 12);
    IterLog cubeLevels;
    REQUIRE(ris_ktxTexture2_IterateLevels(cube, recordIteration, &cubeLevels) == KTX_SUCCESS);
    REQUIRE(cubeLevels.records.size() == 2);
    REQUIRE(cubeLevels.records[0].face_lod_size == ris_ktxTexture2_GetLevelSize(cube, 1));

    // Cubemap: an error from the callback skips the remaining faces of that level only.
    IterLog cubeStop;
    cubeStop.stop_after = 1;
    REQUIRE(ris_ktxTexture2_IterateLevelFaces(cube, recordIteration, &cubeStop) == KTX_INVALID_OPERATION);
    REQUIRE(cubeStop.records.size() == 2);
    ris_ktxTexture2_Destroy(cube);
}

TEST_CASE("ktx ai - IterateLoadLevelFaces on deferred file and memory textures",
          "[ris_ktxTexture2_IterateLoadLevelFaces]")
{
    for (bool deflate : {false, true})
    {
        ktxTexture2* src = makeMipTexture(4, 1, deflate);
        const std::vector<uint8_t> bytes = writeTexture(src);
        ris_ktxTexture2_Destroy(src);

        ktxTexture2* deferred = nullptr;
        REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes.data(), bytes.size(), KTX_TEXTURE_CREATE_NO_FLAGS, &deferred) == KTX_SUCCESS);
        REQUIRE(ris_ktxTexture2_GetPData(deferred) == nullptr);

        IterLog log;
        REQUIRE(ris_ktxTexture2_IterateLoadLevelFaces(deferred, recordIteration, &log) == KTX_SUCCESS);
        REQUIRE(log.records.size() == 4);
        for (size_t i = 0; i < log.records.size(); ++i)
        {
            const int level = 3 - static_cast<int>(i);
            REQUIRE(log.records[i].mip_level == level);
            REQUIRE(log.records[i].width == (8 >> level));
            REQUIRE(log.records[i].pixels_match);
        }
        ris_ktxTexture2_Destroy(deferred);

        // Early stop.
        ktxTexture2* deferredStop = nullptr;
        REQUIRE(ris_ktxTexture2_CreateFromMemory(bytes.data(), bytes.size(), KTX_TEXTURE_CREATE_NO_FLAGS, &deferredStop) == KTX_SUCCESS);
        IterLog stop;
        stop.stop_after = 1;
        REQUIRE(ris_ktxTexture2_IterateLoadLevelFaces(deferredStop, recordIteration, &stop) == KTX_INVALID_OPERATION);
        REQUIRE(stop.records.size() == 1);
        ris_ktxTexture2_Destroy(deferredStop);
    }

    // Already-loaded textures have no stream left to load from.
    ktxTexture2* loaded = makeMipTexture(2, 1, false);
    IterLog log;
    REQUIRE(ris_ktxTexture2_IterateLoadLevelFaces(loaded, recordIteration, &log) == KTX_INVALID_OPERATION);
    ris_ktxTexture2_Destroy(loaded);
}

TEST_CASE("ktx ai - BasisParams noSSE and TextureCreateInfo pDfd defaults and forwarding",
          "[ris_ktxBasisParams][ris_ktxTextureCreateInfo]")
{
    const ris_ktxBasisParams basis = ris_ktxBasisParams_InitDefaults();
    REQUIRE(basis.noSSE == 0);

    ris_ktxTextureCreateInfo defaults = ris_ktxTextureCreateInfo_InitDefaults();
    REQUIRE(defaults.pDfd == nullptr);

    ktxTexture2* reference = makeMipTexture(1, 1, false);
    const uint32_t dfdSize = ris_ktxTexture2_GetDfdSize(reference);
    REQUIRE(dfdSize > 0);
    std::vector<uint32_t> dfd(dfdSize / 4);
    std::memcpy(dfd.data(), ris_ktxTexture2_GetDfd(reference), dfdSize);

    ris_ktxTextureCreateInfo createInfo = ris_ktxTextureCreateInfo_InitDefaults();
    createInfo.vkFormat = VK_FORMAT_UNDEFINED;
    createInfo.baseWidth = 8;
    createInfo.baseHeight = 8;
    createInfo.pDfd = dfd.data();
    ktxTexture2* fromDfd = nullptr;
    REQUIRE(ris_ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &fromDfd) == KTX_SUCCESS);
    REQUIRE(fromDfd != nullptr);
    REQUIRE(ris_ktxTexture2_GetDfdSize(fromDfd) == dfdSize);
    REQUIRE(std::memcmp(ris_ktxTexture2_GetDfd(fromDfd), dfd.data(), dfdSize) == 0);
    // libktx keeps vkFormat as given (VK_FORMAT_UNDEFINED) when the texture is created from a DFD.
    REQUIRE(ris_ktxTexture2_GetVkFormat(fromDfd) == VK_FORMAT_UNDEFINED);
    ris_ktxTexture2_Destroy(fromDfd);

    // noSSE forwarded: compression still succeeds.
    std::vector<uint8_t> pixels(8 * 8 * 4, 90);
    REQUIRE(ris_ktxTexture2_SetImageFromMemory(reference, 0, 0, 0, pixels.data(), pixels.size()) == KTX_SUCCESS);
    ris_ktxBasisParams params = ris_ktxBasisParams_InitDefaults();
    params.compressionLevel = 2;
    params.threadCount = 1;
    params.noSSE = 1;
    REQUIRE(ris_ktxTexture2_CompressBasisEx(reference, &params) == KTX_SUCCESS);
    REQUIRE(ris_ktxTexture2_NeedsTranscoding(reference) != 0);
    ris_ktxTexture2_Destroy(reference);
}

TEST_CASE("ktx ai - IsVideo, GetDuration, GetTimescale and GetLoopcount",
          "[ris_ktxTexture2_IsVideo]")
{
    REQUIRE(ris_ktxTexture2_IsVideo(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetDuration(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetTimescale(nullptr) == 0);
    REQUIRE(ris_ktxTexture2_GetLoopcount(nullptr) == 0);

    ktxTexture2* texture = makeMipTexture(1, 1, false);
    REQUIRE(ris_ktxTexture2_IsVideo(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetDuration(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetTimescale(texture) == 0);
    REQUIRE(ris_ktxTexture2_GetLoopcount(texture) == 0);
    texture->isVideo = KTX_TRUE;
    texture->duration = 120;
    texture->timescale = 30;
    texture->loopcount = 2;
    REQUIRE(ris_ktxTexture2_IsVideo(texture) == 1);
    REQUIRE(ris_ktxTexture2_GetDuration(texture) == 120);
    REQUIRE(ris_ktxTexture2_GetTimescale(texture) == 30);
    REQUIRE(ris_ktxTexture2_GetLoopcount(texture) == 2);
    ris_ktxTexture2_Destroy(texture);
}

// ---------------------------------------------------------------------------
// C++ API
// ---------------------------------------------------------------------------

TEST_CASE("cpp - SupercompressionSchemeString and TranscodeFormatString", "[cpp][strings]")
{
    REQUIRE(std::string(ris_ktx2::SupercompressionSchemeString(ris_ktx2::SupercompressionScheme::Zstd)) ==
            ktxSupercompressionSchemeString(KTX_SS_ZSTD));
    REQUIRE(std::string(ris_ktx2::SupercompressionSchemeString(ris_ktx2::SupercompressionScheme::None)) ==
            ktxSupercompressionSchemeString(KTX_SS_NONE));
    REQUIRE(std::string(ris_ktx2::TranscodeFormatString(ris_ktx2::TranscodeFormat::BC7_RGBA)) ==
            ktxTranscodeFormatString(KTX_TTF_BC7_RGBA));
    REQUIRE(std::string(ris_ktx2::TranscodeFormatString(ris_ktx2::TranscodeFormat::RGBA32)) ==
            ktxTranscodeFormatString(KTX_TTF_RGBA32));
}

TEST_CASE("cpp - IterateLevels, IterateLevelFaces and IterateLoadLevelFaces", "[cpp][iterate]")
{
    ktxTexture2* raw = makeMipTexture(4, 1, true);
    const std::vector<uint8_t> zstdBytes = writeTexture(raw);
    ris_ktxTexture2_Destroy(raw);
    raw = makeMipTexture(4, 1, false);
    const std::vector<uint8_t> plainBytes = writeTexture(raw);
    ris_ktxTexture2_Destroy(raw);

    ris_ktx2::Ktx2Texture tex(plainBytes.data(), plainBytes.size());
    REQUIRE(tex.IsValid());

    std::vector<int> levels;
    std::vector<std::uint64_t> sizes;
    REQUIRE(tex.IterateLevels([&](int mip_level, int face, int width, int height, int depth,
                                  std::uint64_t face_lod_size, void* pixels) {
        REQUIRE(face == 0);
        REQUIRE(width == (8 >> mip_level));
        REQUIRE(height == (8 >> mip_level));
        REQUIRE(depth == 1);
        REQUIRE(pixels != nullptr);
        levels.push_back(mip_level);
        sizes.push_back(face_lod_size);
        return ris_ktx2::KtxErrorCode::Success;
    }) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(levels == std::vector<int>{3, 2, 1, 0});
    REQUIRE(sizes[3] == tex.GetLevelSize(0));

    int faceCalls = 0;
    REQUIRE(tex.IterateLevelFaces([&](int, int, int, int, int, std::uint64_t, void*) {
        ++faceCalls;
        return ris_ktx2::KtxErrorCode::Success;
    }) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(faceCalls == 4);

    int earlyCalls = 0;
    REQUIRE(tex.IterateLevels([&](int, int, int, int, int, std::uint64_t, void*) {
        ++earlyCalls;
        return ris_ktx2::KtxErrorCode::InvalidOperation;
    }) == ris_ktx2::KtxErrorCode::InvalidOperation);
    REQUIRE(earlyCalls == 1);

    REQUIRE(tex.IterateLevels(nullptr) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(tex.IterateLevelFaces(nullptr) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(tex.IterateLoadLevelFaces(nullptr) == ris_ktx2::KtxErrorCode::InvalidValue);

    ris_ktx2::Ktx2Texture empty;
    int emptyCalls = 0;
    auto counter = [&](int, int, int, int, int, std::uint64_t, void*) {
        ++emptyCalls;
        return ris_ktx2::KtxErrorCode::Success;
    };
    REQUIRE(empty.IterateLevels(counter) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(empty.IterateLevelFaces(counter) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(empty.IterateLoadLevelFaces(counter) == ris_ktx2::KtxErrorCode::InvalidValue);
    REQUIRE(emptyCalls == 0);

    // Deferred load (Zstd supercompressed, loaded with NoFlags): data is inflated per level.
    ris_ktx2::Ktx2Texture deferred(zstdBytes.data(), zstdBytes.size(), ris_ktx2::TextureCreateFlags::NoFlags);
    REQUIRE(deferred.IsValid());
    REQUIRE(deferred.GetPData() == nullptr);
    std::vector<int> loadedLevels;
    std::vector<uint8_t> firstBytes;
    REQUIRE(deferred.IterateLoadLevelFaces([&](int mip_level, int, int width, int, int, std::uint64_t face_lod_size, void* pixels) {
        REQUIRE(width == (8 >> mip_level));
        REQUIRE(pixels != nullptr);
        loadedLevels.push_back(mip_level);
        firstBytes.push_back(static_cast<uint8_t*>(pixels)[0]);
        REQUIRE(face_lod_size == static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(width) * 4u);
        return ris_ktx2::KtxErrorCode::Success;
    }) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(loadedLevels == std::vector<int>{3, 2, 1, 0});
    REQUIRE(firstBytes == std::vector<uint8_t>{3 * 16 + 1, 2 * 16 + 1, 1 * 16 + 1, 0 * 16 + 1});

    ris_ktx2::Ktx2Texture deferredStop(plainBytes.data(), plainBytes.size(), ris_ktx2::TextureCreateFlags::NoFlags);
    int stopCalls = 0;
    REQUIRE(deferredStop.IterateLoadLevelFaces([&](int, int, int, int, int, std::uint64_t, void*) {
        ++stopCalls;
        return ris_ktx2::KtxErrorCode::InvalidOperation;
    }) == ris_ktx2::KtxErrorCode::InvalidOperation);
    REQUIRE(stopCalls == 1);
}

TEST_CASE("cpp - BasisParams no_sse and TextureCreateInfo p_dfd defaults and forwarding",
          "[cpp][BasisParams][TextureCreateInfo]")
{
    REQUIRE(ris_ktx2::BasisParams().no_sse == false);
    REQUIRE(ris_ktxBasisParams_InitDefaults().noSSE == 0);
    REQUIRE(ris_ktx2::TextureCreateInfo().p_dfd == nullptr);
    REQUIRE(ris_ktxTextureCreateInfo_InitDefaults().pDfd == nullptr);

    ris_ktx2::TextureCreateInfo refInfo;
    refInfo.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    refInfo.base_width = 4;
    refInfo.base_height = 4;
    ris_ktx2::Ktx2Texture reference(refInfo);
    REQUIRE(reference.IsValid());
    const uint32_t dfdSize = reference.GetDfdSize();
    std::vector<uint32_t> dfd(dfdSize / 4);
    std::memcpy(dfd.data(), reference.GetDfd(), dfdSize);

    ris_ktx2::TextureCreateInfo dfdInfo;
    dfdInfo.vk_format = VK_FORMAT_UNDEFINED;
    dfdInfo.base_width = 4;
    dfdInfo.base_height = 4;
    dfdInfo.p_dfd = dfd.data();
    ris_ktx2::Ktx2Texture fromDfd(dfdInfo);
    REQUIRE(fromDfd.IsValid());
    REQUIRE(fromDfd.GetDfdSize() == dfdSize);
    REQUIRE(std::memcmp(fromDfd.GetDfd(), dfd.data(), dfdSize) == 0);
    // libktx keeps vkFormat as given (VK_FORMAT_UNDEFINED) when the texture is created from a DFD.
    REQUIRE(fromDfd.GetVkFormat() == VK_FORMAT_UNDEFINED);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 8;
    info.base_height = 8;
    ris_ktx2::Ktx2Texture tex(info);
    std::vector<uint8_t> pixels(8 * 8 * 4, 77);
    REQUIRE(tex.SetImageFromMemory(0, 0, 0, pixels.data(), pixels.size()) == ris_ktx2::KtxErrorCode::Success);
    ris_ktx2::BasisParams params;
    params.compression_level = 2;
    params.thread_count = 1;
    params.no_sse = true;
    REQUIRE(tex.CompressBasisEx(params) == ris_ktx2::KtxErrorCode::Success);
    REQUIRE(tex.NeedsTranscoding());
}

TEST_CASE("cpp - IsVideo, GetDuration, GetTimescale and GetLoopcount", "[cpp][video]")
{
    ris_ktx2::Ktx2Texture empty;
    REQUIRE_FALSE(empty.IsVideo());
    REQUIRE(empty.GetDuration() == 0);
    REQUIRE(empty.GetTimescale() == 0);
    REQUIRE(empty.GetLoopcount() == 0);

    ris_ktx2::TextureCreateInfo info;
    info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
    info.base_width = 4;
    info.base_height = 4;
    ris_ktx2::Ktx2Texture tex(info);
    REQUIRE(tex.IsValid());
    REQUIRE_FALSE(tex.IsVideo());
    REQUIRE(tex.GetDuration() == 0);
    REQUIRE(tex.GetTimescale() == 0);
    REQUIRE(tex.GetLoopcount() == 0);
}

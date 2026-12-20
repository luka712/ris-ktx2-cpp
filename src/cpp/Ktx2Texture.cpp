// src/cpp/Ktx2Texture.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API (no direct libktx calls).

#include "ris-ktx2/Ktx2Texture.hpp"
#include "ris_ktx.hpp"
#include "ris_ktxBasisParams.hpp"

namespace ris_ktx2 {
    static ris_ktxTextureCreateInfo toCreateInfo(const TextureCreateInfo &createInfo) {
        ris_ktxTextureCreateInfo info = ris_ktxTextureCreateInfo_InitDefaults();
        info.vkFormat = static_cast<uint32_t>(createInfo.vkFormat);
        info.baseWidth = createInfo.baseWidth;
        info.baseHeight = createInfo.baseHeight;
        info.baseDepth = createInfo.baseDepth;
        info.numDimensions = createInfo.numDimensions;
        info.numLevels = createInfo.numLevels;
        info.numLayers = createInfo.numLayers;
        info.numFaces = createInfo.numFaces;
        info.isArray = createInfo.isArray ? 1u : 0u;
        info.generateMipmaps = createInfo.generateMipmaps ? 1u : 0u;
        return info;
    }

    Ktx2Texture::Ktx2Texture(ktxTexture2 *texture) noexcept : m_texture(texture) {
    }

    Ktx2Texture::Ktx2Texture(const char *filePath, TextureCreateFlags createFlags) {
        m_lastError = filePath != nullptr
                          ? static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromNamedFile(filePath, static_cast<ktxTextureCreateFlags>(createFlags), &m_texture))
                          : KtxErrorCode::INVALID_VALUE;
    }

    Ktx2Texture::Ktx2Texture(const TextureCreateInfo &createInfo,
                             TextureCreateStorage storageAllocation) {
        const ris_ktxTextureCreateInfo cInfo = toCreateInfo(createInfo);
        m_lastError = static_cast<KtxErrorCode>(ris_ktxTexture2_Create(&cInfo, static_cast<uint32_t>(storageAllocation), &m_texture));
    }

    Ktx2Texture::Ktx2Texture(const uint8_t *bytes, size_t size, TextureCreateFlags createFlags) {
        m_lastError = static_cast<KtxErrorCode>(ris_ktxTexture2_CreateFromMemory(bytes, size, static_cast<ktxTextureCreateFlags>(createFlags), &m_texture));
    }

    Ktx2Texture::~Ktx2Texture() {
        reset();
    }

    Ktx2Texture::Ktx2Texture(Ktx2Texture &&other) noexcept : m_texture(other.m_texture),
                                                              m_lastError(other.m_lastError) {
        other.m_texture = nullptr;
    }

    Ktx2Texture &Ktx2Texture::operator=(Ktx2Texture &&other) noexcept {
        if (this != &other) {
            reset(other.m_texture);
            m_lastError = other.m_lastError;
            other.m_texture = nullptr;
        }
        return *this;
    }

    bool Ktx2Texture::isValid() const noexcept { return m_texture != nullptr; }
    Ktx2Texture::operator bool() const noexcept { return m_texture != nullptr; }
    KtxErrorCode Ktx2Texture::getLastError() const noexcept { return m_lastError; }

    void Ktx2Texture::reset() noexcept {
        reset(nullptr);
    }

    void Ktx2Texture::reset(ktxTexture2 *texture) noexcept {
        if (m_texture != nullptr) {
            ris_ktxTexture2_Destroy(m_texture);
        }
        m_texture = texture;
    }

    // Creation

    KtxErrorCode Ktx2Texture::createCopy(Ktx2Texture &outTexture) const {
        outTexture.reset();
        if (m_texture == nullptr) {
            outTexture.m_lastError = KtxErrorCode::INVALID_VALUE;
            return KtxErrorCode::INVALID_VALUE;
        }
        ktxTexture2 *raw = nullptr;
        KTX_error_code result = ris_ktxTexture2_CreateCopy(m_texture, &raw);
        if (result == KTX_SUCCESS) outTexture.reset(raw);
        outTexture.m_lastError = static_cast<KtxErrorCode>(result);
        return static_cast<KtxErrorCode>(result);
    }

    // File & Memory I/O

    KtxErrorCode Ktx2Texture::writeToNamedFile(const char *dstname) const {
        if (m_texture == nullptr || dstname == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToNamedFile(m_texture, dstname));
    }

    KtxErrorCode Ktx2Texture::writeToMemory(uint8_t **bytes, size_t *size) const {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_WriteToMemory(m_texture, bytes, size));
    }

    void Ktx2Texture::freeMemory(uint8_t *bytes) {
        ris_ktxTexture2_FreeMemory(bytes);
    }

    // Image Data, Compression, Transcoding & Conversion

    KtxErrorCode Ktx2Texture::setImageFromMemory(uint32_t level, uint32_t layer, uint32_t faceSlice,
                                                   const uint8_t *src, size_t srcSize) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_SetImageFromMemory(m_texture, level, layer, faceSlice, src, srcSize));
    }

    KtxErrorCode Ktx2Texture::compressBasis(uint32_t quality) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressBasis(m_texture, quality));
    }

    KtxErrorCode Ktx2Texture::compressBasisEx(const BasisParams &params) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        ris_ktxBasisParams copy = ris_ktxBasisParams_InitDefaults();
        copy.compressionLevel = params.compressionLevel;
        copy.qualityLevel = params.qualityLevel;
        copy.normalMap = params.normalMap ? 1u : 0u;
        copy.threadCount = params.threadCount;
        copy.uastc = params.uastc ? 1u : 0u;
        copy.uastcFlags = static_cast<ktx_pack_uastc_flag_bits_e>(params.uastcFlags);
        copy.uastcRDO = params.uastcRDO ? 1u : 0u;
        copy.uastcRDOQualityScalar = params.uastcRDOQualityScalar;
        copy.verbose = params.verbose ? 1u : 0u;
        for (int i = 0; i < 4; ++i) copy.inputSwizzle[i] = params.inputSwizzle[i];
        copy.maxEndpoints = params.maxEndpoints;
        copy.endpointRDOThreshold = params.endpointRDOThreshold;
        copy.maxSelectors = params.maxSelectors;
        copy.selectorRDOThreshold = params.selectorRDOThreshold;
        copy.noEndpointRDO = params.noEndpointRDO ? 1u : 0u;
        copy.noSelectorRDO = params.noSelectorRDO ? 1u : 0u;
        copy.separateRGToRGB_A = params.separateRGToRGB_A ? 1u : 0u;
        copy.preSwizzle = params.preSwizzle ? 1u : 0u;
        copy.uastcRDODictSize = params.uastcRDODictSize;
        copy.uastcRDOMaxSmoothBlockErrorScale = params.uastcRDOMaxSmoothBlockErrorScale;
        copy.uastcRDOMaxSmoothBlockStdDev = params.uastcRDOMaxSmoothBlockStdDev;
        copy.uastcRDODontFavorSimplerModes = params.uastcRDODontFavorSimplerModes ? 1u : 0u;
        copy.uastcRDONoMultithreading = params.uastcRDONoMultithreading ? 1u : 0u;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressBasisEx(m_texture, &copy));
    }

    KtxErrorCode Ktx2Texture::compressAstc(uint32_t quality) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressAstc(m_texture, quality));
    }

    KtxErrorCode Ktx2Texture::compressAstcEx(const AstcParams &params) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        ris_ktxAstcParams copy = ris_ktxAstcParams_InitDefaults();
        copy.qualityLevel = params.qualityLevel;
        copy.verbose = params.verbose ? 1u : 0u;
        copy.blockDimension = params.blockDimension;
        for (int i = 0; i < 4; ++i) copy.inputSwizzle[i] = params.inputSwizzle[i];
        copy.mode = static_cast<ktx_pack_astc_encoder_mode_e>(params.mode);
        copy.normalMap = params.normalMap ? 1u : 0u;
        copy.threadCount = params.threadCount;
        copy.perceptual = params.perceptual ? 1u : 0u;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_CompressAstcEx(m_texture, &copy));
    }

    KtxErrorCode Ktx2Texture::transcodeBasis(TranscodeFormat fmt, TranscodeFlags transcodeFlags) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_TranscodeBasis(m_texture, static_cast<ktx_transcode_fmt_e>(fmt),
                                                                        static_cast<ktx_transcode_flags>(transcodeFlags)));
    }

    KtxErrorCode Ktx2Texture::decodeAstc() {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_DecodeAstc(m_texture));
    }

    KtxErrorCode Ktx2Texture::convertCompact(VkFormat vkFormat, Ktx2Texture &outTexture) const {
        outTexture.reset();
        ktxTexture2 *raw = nullptr;
        KTX_error_code result = ris_ktxTexture2_ConvertCompact(m_texture, vkFormat, &raw);
        if (result == KTX_SUCCESS) outTexture.reset(raw);
        outTexture.m_lastError = static_cast<KtxErrorCode>(result);
        return static_cast<KtxErrorCode>(result);
    }

    KtxErrorCode Ktx2Texture::deflateZlib(uint32_t level) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_DeflateZLIB(m_texture, level));
    }

    KtxErrorCode Ktx2Texture::deflateZstd(uint32_t level) {
        if (m_texture == nullptr) return KtxErrorCode::INVALID_VALUE;
        return static_cast<KtxErrorCode>(ris_ktxTexture2_DeflateZstd(m_texture, level));
    }

    // Queries

    uint32_t Ktx2Texture::getWidth() const { return ris_ktxTexture2_GetWidth(m_texture); }
    uint32_t Ktx2Texture::getHeight() const { return ris_ktxTexture2_GetHeight(m_texture); }
    uint32_t Ktx2Texture::getDepth() const { return ris_ktxTexture2_GetDepth(m_texture); }
    uint32_t Ktx2Texture::getNumDimensions() const { return ris_ktxTexture2_GetNumDimensions(m_texture); }
    bool Ktx2Texture::isCompressed() const { return ris_ktxTexture2_IsCompressed(m_texture) != 0; }
    bool Ktx2Texture::getGenerateMipmaps() const { return ris_ktxTexture2_GetGenerateMipmaps(m_texture) != 0; }
    size_t Ktx2Texture::getDataSize() const { return ris_ktxTexture2_GetDataSize(m_texture); }
    size_t Ktx2Texture::getDataSizeUncompressed() const { return ris_ktxTexture2_GetDataSizeUncompressed(m_texture); }

    KtxErrorCode Ktx2Texture::loadImageData(uint8_t *buffer, size_t bufferSize) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_LoadImageData(m_texture, buffer, bufferSize));
    }

    KtxErrorCode Ktx2Texture::loadDeflatedImageData(uint8_t *buffer, size_t bufferSize) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_LoadDeflatedImageData(m_texture, buffer, bufferSize));
    }
    unsigned char *Ktx2Texture::getPData() const { return ris_ktxTexture2_GetPData(m_texture); }
    uint32_t Ktx2Texture::getNumLevels() const { return ris_ktxTexture2_GetNumLevels(m_texture); }
    uint32_t Ktx2Texture::getNumLayers() const { return ris_ktxTexture2_GetNumLayers(m_texture); }
    bool Ktx2Texture::isArray() const { return ris_ktxTexture2_IsArray(m_texture) != 0; }
    uint32_t Ktx2Texture::getNumFaces() const { return ris_ktxTexture2_GetNumFaces(m_texture); }
    bool Ktx2Texture::isCubemap() const { return ris_ktxTexture2_IsCubemap(m_texture) != 0; }
    uint32_t Ktx2Texture::getRowPitch(uint32_t level) const { return ris_ktxTexture2_GetRowPitch(m_texture, level); }
    uint32_t Ktx2Texture::getElementSize() const { return ris_ktxTexture2_GetElementSize(m_texture); }
    VkFormat Ktx2Texture::getVkFormat() const { return ris_ktxTexture2_GetVkFormat(m_texture); }
    uint8_t *Ktx2Texture::getData() const { return ris_ktxTexture2_GetData(m_texture); }
    bool Ktx2Texture::needsTranscoding() const { return ris_ktxTexture2_NeedsTranscoding(m_texture) != 0; }
    size_t Ktx2Texture::getImageSize(uint32_t level) const { return ris_ktxTexture2_GetImageSize(m_texture, level); }
    size_t Ktx2Texture::getLevelSize(uint32_t level) const { return ris_ktxTexture2_GetLevelSize(m_texture, level); }

    SupercompressionScheme Ktx2Texture::getSupercompressionScheme() const {
        return static_cast<SupercompressionScheme>(ris_ktxTexture2_GetSupercompressionScheme(m_texture));
    }

    KtxErrorCode Ktx2Texture::getImageOffset(uint32_t level, uint32_t layer, uint32_t faceSlice,
                                               size_t *pOffset) const {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_GetImageOffset(m_texture, level, layer, faceSlice, pOffset));
    }

    ColorModel Ktx2Texture::getColorModel() const {
        if (m_texture == nullptr) return ColorModel::UNSPECIFIED;
        return static_cast<ColorModel>(ris_ktxTexture2_GetColorModel_e(m_texture));
    }

    TransferFunction Ktx2Texture::getTransferFunction() const {
        return static_cast<TransferFunction>(ris_ktxTexture2_GetTransferFunction_e(m_texture));
    }

    Primaries Ktx2Texture::getPrimaries() const {
        return static_cast<Primaries>(ris_ktxTexture2_GetPrimaries_e(m_texture));
    }

    KtxErrorCode Ktx2Texture::setTransferFunction(TransferFunction transferFunction) {
        return static_cast<KtxErrorCode>(
            ris_ktxTexture2_SetTransferFunction(m_texture, static_cast<khr_df_transfer_e>(transferFunction)));
    }

    KtxErrorCode Ktx2Texture::setPrimaries(Primaries primaries) {
        return static_cast<KtxErrorCode>(
            ris_ktxTexture2_SetPrimaries(m_texture, static_cast<khr_df_primaries_e>(primaries)));
    }
    bool Ktx2Texture::getPremultipliedAlpha() const { return ris_ktxTexture2_GetPremultipliedAlpha(m_texture) != 0; }
    uint32_t Ktx2Texture::getNumComponents() const { return ris_ktxTexture2_GetNumComponents(m_texture); }

    KtxErrorCode Ktx2Texture::getComponentInfo(uint32_t *numComponents, uint32_t *componentByteLength) const {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_GetComponentInfo(m_texture, numComponents, componentByteLength));
    }

    uint32_t *Ktx2Texture::getDfd() const { return ris_ktxTexture2_GetDfd(m_texture); }
    uint32_t Ktx2Texture::getDfdSize() const { return ris_ktxTexture2_GetDfdSize(m_texture); }

    KtxErrorCode Ktx2Texture::getOrientation(ktxOrientationX *x, ktxOrientationY *y, ktxOrientationZ *z) const {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_GetOrientation(m_texture, x, y, z));
    }

    // Key-Value Metadata

    KtxErrorCode Ktx2Texture::addKVPair(const char *key, uint32_t valueLen, const void *value) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_AddKVPair(m_texture, key, valueLen, value));
    }

    KtxErrorCode Ktx2Texture::addKVPairString(const char *key, const char *value) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_AddKVPairString(m_texture, key, value));
    }

    KtxErrorCode Ktx2Texture::deleteKVPair(const char *key) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_DeleteKVPair(m_texture, key));
    }

    KtxErrorCode Ktx2Texture::findValue(const char *key, uint32_t *pValueLen, void **pValue) const {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_FindValue(m_texture, key, pValueLen, pValue));
    }

    uint32_t Ktx2Texture::getKVPairCount() const { return ris_ktxTexture2_GetKVPairCount(m_texture); }

    KtxErrorCode Ktx2Texture::getKVPair(uint32_t index, const char **key, uint32_t *keyLen, const void **value,
                                          uint32_t *valueLen) const {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_GetKVPair(m_texture, index, key, keyLen, value, valueLen));
    }

    uint8_t *Ktx2Texture::getKVData() const { return ris_ktxTexture2_GetKVData(m_texture); }
    uint32_t Ktx2Texture::getKVDataLen() const { return ris_ktxTexture2_GetKVDataLen(m_texture); }

    // OpenGL Upload

    KtxErrorCode Ktx2Texture::glUpload(GLuint *pTexture, GLenum *pTarget, GLenum *pGlerror) {
        return static_cast<KtxErrorCode>(ris_ktxTexture2_GLUpload(m_texture, pTexture, pTarget, pGlerror));
    }

    // Free Functions

    KtxErrorCode getFormatInfo(VkFormat vkFormat, ris_ktxFormatInfo &outInfo) {
        return static_cast<KtxErrorCode>(ris_ktxGetFormatInfo(vkFormat, &outInfo));
    }

    KtxErrorCode loadOpenGL(PFNGLGETPROCADDRESS pfnGLGetProcAddress) {
        return static_cast<KtxErrorCode>(ris_ktxLoadOpenGL(pfnGLGetProcAddress));
    }

    const char *errorString(KtxErrorCode error) {
        return ris_ktxErrorString(static_cast<KTX_error_code>(error));
    }
} // namespace ris_ktx2

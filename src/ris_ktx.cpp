// src/ris_ktx.cpp

#include "ris_ktx.hpp"
#include "ris_ktx_logging.hpp"
#include <spdlog/spdlog.h>
#include <cstdlib>
#include <cstring>

static_assert(sizeof(GLuint) == sizeof(uint32_t), "GLuint must be 32-bit for the C ABI");
static_assert(sizeof(GLenum) == sizeof(uint32_t), "GLenum must be 32-bit for the C ABI");

// ---------------------------------------------------------------------------
// Creation & Destruction
// ---------------------------------------------------------------------------
#pragma region Creation_Destruction

API_EXPORT KTX_error_code ris_ktxTexture2_Create(
	const ris_ktxTextureCreateInfo* createInfo,
	uint32_t storageAllocation,
	ktxTexture2** outTexture)
{
	ris_ktxLogging_MaybeInitFromEnv();

	ktxTextureCreateInfo ktxCreateInfo = {};
	ktxCreateInfo.baseWidth = createInfo->baseWidth;
	ktxCreateInfo.baseHeight = createInfo->baseHeight;
	ktxCreateInfo.baseDepth = createInfo->baseDepth > 0 ? createInfo->baseDepth : 1;
	ktxCreateInfo.numDimensions = createInfo->numDimensions > 0 ? createInfo->numDimensions : 2;
	ktxCreateInfo.numLevels = createInfo->numLevels > 0 ? createInfo->numLevels : 1;
	ktxCreateInfo.numLayers = createInfo->numLayers > 0 ? createInfo->numLayers : 1;
	ktxCreateInfo.numFaces = createInfo->numFaces > 0 ? createInfo->numFaces : 1;
	ktxCreateInfo.isArray = createInfo->isArray ? KTX_TRUE : KTX_FALSE;
	ktxCreateInfo.generateMipmaps = createInfo->generateMipmaps ? KTX_TRUE : KTX_FALSE;
	ktxCreateInfo.vkFormat = createInfo->vkFormat;
	ktxCreateInfo.pDfd = nullptr; // Used only if vkFormat is VK_FORMAT_UNDEFINED, which we don't support for creation at this time.
	ktxCreateInfo.glInternalformat = 0; // Ignored when creating a ktxTexture2, as it's used by ktxTexture1, but must be set to 0 to avoid validation errors in ktxTexture2_Create().

	ktxTextureCreateStorageEnum storageAllocationEnum = static_cast<ktxTextureCreateStorageEnum>(storageAllocation);
	return ktxTexture2_Create(&ktxCreateInfo, storageAllocationEnum, outTexture);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromNamedFile(
	const char* filename,
	ktxTextureCreateFlags flags,
	ktxTexture2** outTexture)
{
	ris_ktxLogging_MaybeInitFromEnv();
	return ktxTexture2_CreateFromNamedFile(filename, flags, outTexture);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromMemory(
	const uint8_t* bytes,
	size_t size,
	ktxTextureCreateFlags flags,
	ktxTexture2** outTexture)
{
	ris_ktxLogging_MaybeInitFromEnv();
	if (bytes == nullptr || size == 0 || outTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_CreateFromMemory: bytes or outTexture is null, or size is 0");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_CreateFromMemory(bytes, size, flags, outTexture);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateCopy( ktxTexture2 *orig, ktxTexture2 **newTex) {
	return ktxTexture2_CreateCopy(orig, newTex);
}

API_EXPORT void ris_ktxTexture2_Destroy(const ktxTexture2* tex)
{
	ktxTexture_Destroy(ktxTexture(tex));
}

#pragma endregion

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------
#pragma region File_IO

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToNamedFile(
	const ktxTexture2* tex,
	const char* const dstname)
{
	return ktxTexture_WriteToNamedFile(ktxTexture(tex), dstname);
}

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToMemory(
	const ktxTexture2* tex,
	uint8_t** outBytes,
	size_t* outSize)
{
	if (tex == nullptr || outBytes == nullptr || outSize == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WriteToMemory: tex, outBytes or outSize is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_WriteToMemory(ktxTexture(tex), outBytes, outSize);
}

API_EXPORT void ris_ktxTexture2_FreeMemory(uint8_t* bytes)
{
	// libktx allocates the WriteToMemory block with malloc.
	free(bytes);
}

#pragma endregion

// ---------------------------------------------------------------------------
// Image Data Manipulation
// ---------------------------------------------------------------------------
#pragma region Image_Data_Manipulation

API_EXPORT KTX_error_code ris_ktxTexture2_SetImageFromMemory(
	ktxTexture2* tex,
	uint32_t level,
	uint32_t layer,
	uint32_t faceSlice,
	const uint8_t* src,
	size_t srcSize)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_SetImageFromMemory: tex is null");
		return KTX_INVALID_VALUE;
	}

	if (ris_ktxLogging_IsEnabled()) {
		spdlog::debug("ris_ktxTexture2_SetImageFromMemory: level={}, layer={}, faceSlice={}, src={:p}, srcSize={}",
			level, layer, faceSlice, static_cast<const void*>(src), srcSize);
	}

	return ktxTexture_SetImageFromMemory(ktxTexture(tex), level, layer, faceSlice, src, srcSize);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressBasis(ktxTexture2* tex, uint32_t quality)
{
	return ktxTexture2_CompressBasis(tex, quality);	
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressBasisEx(
	ktxTexture2* tex,
	const ris_ktxBasisParams* params)
{
	ktxBasisParams ktxParams = {};
	ktxParams.structSize = sizeof(ktxBasisParams);
	ktxParams.uastc = params->uastc;
	ktxParams.uastcFlags = params->uastcFlags;
	ktxParams.qualityLevel = params->qualityLevel;
	ktxParams.compressionLevel = params->compressionLevel;
	ktxParams.normalMap = params->normalMap;
	ktxParams.threadCount = params->threadCount;
	ktxParams.uastcRDO = params->uastcRDO ? KTX_TRUE : KTX_FALSE;
	ktxParams.uastcRDOQualityScalar = params->uastcRDOQualityScalar;
	for (int i = 0; i < 4; ++i) {
		ktxParams.inputSwizzle[i] = params->inputSwizzle[i];
	}
	ktxParams.verbose = params->verbose;

	if (ris_ktxLogging_IsEnabled()) {
		char swizzle[5] = { params->inputSwizzle[0], params->inputSwizzle[1],
		                    params->inputSwizzle[2], params->inputSwizzle[3], '\0' };
		spdlog::debug("ris_ktxTexture2_CompressBasisEx: uastc={}, quality={}, compression={}, uastcRDO={}, uastcRDOQualityScalar={}, inputSwizzle={:?}, verbose={}",
			params->uastc, params->qualityLevel, params->compressionLevel,
			params->uastcRDO, params->uastcRDOQualityScalar, swizzle, params->verbose);
	}

	return ktxTexture2_CompressBasisEx(tex, &ktxParams);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressAstc(ktxTexture2* tex, uint32_t quality) {
	return ktxTexture2_CompressAstc(tex, quality);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressAstcEx(ktxTexture2* tex, ris_ktxAstcParams* params) {
	ktxAstcParams ktxParams = {0};
	ktxParams.structSize = sizeof(ktxParams);
	ktxParams.qualityLevel = params->qualityLevel;
	ktxParams.blockDimension = params->blockDimension;
	ktxParams.mode = params->mode;
	ktxParams.normalMap = params->normalMap ? KTX_TRUE : KTX_FALSE;
	ktxParams.perceptual = false;
	ktxParams.threadCount = params->threadCount > 0 ? params->threadCount : 1;
	for (int i = 0; i < 4; ++i) {
		ktxParams.inputSwizzle[i] = params->inputSwizzle[i];
	}
	ktxParams.verbose = params->verbose;

	if (ris_ktxLogging_IsEnabled()) {
		char swizzle[5] = { params->inputSwizzle[0], params->inputSwizzle[1],
							params->inputSwizzle[2], params->inputSwizzle[3], '\0' };
		spdlog::debug("ris_ktxTexture2_CompressAstcEx: quality={}, blockDimension={}, inputSwizzle={:?}, verbose={}",
		 std::to_string(params->qualityLevel), std::to_string(params->blockDimension), swizzle, params->verbose);
	}

	return ktxTexture2_CompressAstcEx(tex, &ktxParams);
}

API_EXPORT KTX_error_code ris_ktxTexture2_TranscodeBasis(
	ktxTexture2* texture,
	ktx_transcode_fmt_e outputFormat,
	ktx_transcode_flags transcodeFlags)
{
	return ktxTexture2_TranscodeBasis(texture, outputFormat, transcodeFlags);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DecodeAstc(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_DecodeAstc: tex is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_DecodeAstc(tex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeflateZLIB(ktxTexture2* texture, const ktx_uint32_t compressionLevel) {
	return ktxTexture2_DeflateZLIB(texture, compressionLevel);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeflateZstd(ktxTexture2* texture, const ktx_uint32_t compressionLevel) {
	return ktxTexture2_DeflateZstd(texture, compressionLevel);
}

#pragma endregion

// ---------------------------------------------------------------------------
// Query Helpers
// ---------------------------------------------------------------------------
#pragma region Query_Helpers

API_EXPORT uint32_t ris_ktxTexture2_GetWidth(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetWidth: tex is null");
		return 0;
	}
	return tex->baseWidth;
}

API_EXPORT uint32_t ris_ktxTexture2_GetHeight(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetHeight: tex is null");
		return 0;
	}
	return tex->baseHeight;
}

API_EXPORT uint32_t ris_ktxTexture2_GetDepth(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetDepth: tex is null");
		return 0;
	}
	return tex->baseDepth;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumDimensions(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetNumDimensions: tex is null");
		return 0;
	}
	return tex->numDimensions;
}

API_EXPORT uint32_t ris_ktxTexture2_IsCompressed(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_IsCompressed: tex is null");
		return 0;
	}
	return tex->isCompressed ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetGenerateMipmaps(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetGenerateMipmaps: tex is null");
		return 0;
	}
	return tex->generateMipmaps ? 1 : 0;
}

API_EXPORT size_t ris_ktxTexture2_GetDataSize(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetDataSize: tex is null");
		return 0;
	}
	return tex->dataSize;
}

API_EXPORT unsigned char* ris_ktxTexture2_GetPData(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetPData: tex is null");
		return nullptr;
	}
	return tex->pData;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumLevels(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetNumLevels: tex is null");
		return 0;
	}
	return tex->numLevels;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumLayers(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetNumLayers: tex is null");
		return 0;
	}
	return tex->numLayers;
}

API_EXPORT uint32_t ris_ktxTexture2_IsArray(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_IsArray: tex is null");
		return 0;
	}
	return tex->isArray ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumFaces(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetNumFaces: tex is null");
		return 0;
	}
	return tex->numFaces;
}

API_EXPORT uint32_t ris_ktxTexture2_IsCubemap(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_IsCubemap: tex is null");
		return 0;
	}
	return tex->isCubemap ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetRowPitch(const ktxTexture2* tex, uint32_t level)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetRowPitch: tex is null");
		return 0;
	}
	return ktxTexture_GetRowPitch(ktxTexture(tex), level);
}

API_EXPORT
uint32_t ris_ktxTexture2_GetElementSize(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetElementSize: tex is null");
		return 0;
	}
	return ktxTexture_GetElementSize(ktxTexture(tex));
}

API_EXPORT VkFormat ris_ktxTexture2_GetVkFormat(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetVkFormat: tex is null");
		return VK_FORMAT_UNDEFINED;
	}
	return static_cast<VkFormat>(tex->vkFormat);
}

API_EXPORT uint8_t* ris_ktxTexture2_GetData(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetData: tex is null");
		return nullptr;
	}
	return ktxTexture_GetData(ktxTexture(tex));
}

API_EXPORT uint32_t ris_ktxTexture2_NeedsTranscoding(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_NeedsTranscoding: tex is null");
		return 0;
	}
	return ktxTexture2_NeedsTranscoding(tex) == KTX_TRUE ? 1 : 0;
}

API_EXPORT size_t ris_ktxTexture2_GetImageSize(const ktxTexture2* tex, uint32_t level)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetImageSize: tex is null");
		return 0;
	}
	return ktxTexture_GetImageSize(ktxTexture(tex), level);
}

API_EXPORT ktxSupercmpScheme ris_ktxTexture2_GetSupercompressionScheme(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetSupercompressionScheme: tex is null");
		return KTX_SS_NONE;
	}
	return tex->supercompressionScheme;
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetImageOffset(
	const ktxTexture2* tex,
	uint32_t level,
	uint32_t layer,
	uint32_t faceSlice,
	size_t* pOffset)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetImageOffset: tex is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_GetImageOffset(ktxTexture(tex), level, layer, faceSlice, pOffset);
}

API_EXPORT khr_df_model_e ris_ktxTexture2_GetColorModel_e(ktxTexture2 *tex) {
	return ktxTexture2_GetColorModel_e(tex);
}

API_EXPORT khr_df_transfer_e ris_ktxTexture2_GetTransferFunction_e(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetTransferFunction_e: tex is null");
		return KHR_DF_TRANSFER_UNSPECIFIED;
	}
	return ktxTexture2_GetTransferFunction_e(tex);
}

API_EXPORT khr_df_primaries_e ris_ktxTexture2_GetPrimaries_e(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetPrimaries_e: tex is null");
		return KHR_DF_PRIMARIES_UNSPECIFIED;
	}
	return ktxTexture2_GetPrimaries_e(tex);
}

API_EXPORT uint32_t ris_ktxTexture2_GetPremultipliedAlpha(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetPremultipliedAlpha: tex is null");
		return 0;
	}
	return ktxTexture2_GetPremultipliedAlpha(tex) ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumComponents(ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetNumComponents: tex is null");
		return 0;
	}
	return ktxTexture2_GetNumComponents(tex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetComponentInfo(
	ktxTexture2* tex,
	uint32_t* numComponents,
	uint32_t* componentByteLength)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetComponentInfo: tex is null");
		return KTX_INVALID_VALUE;
	}
	ktx_uint32_t nc = 0;
	ktx_uint32_t cbl = 0;
	ktxTexture2_GetComponentInfo(tex, &nc, &cbl);
	if (numComponents != nullptr)
	{
		*numComponents = nc;
	}
	if (componentByteLength != nullptr)
	{
		*componentByteLength = cbl;
	}
	return KTX_SUCCESS;
}

API_EXPORT uint32_t* ris_ktxTexture2_GetDfd(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetDfd: tex is null");
		return nullptr;
	}
	return tex->pDfd;
}

API_EXPORT uint32_t ris_ktxTexture2_GetDfdSize(const ktxTexture2* tex)
{
	if (tex == nullptr || tex->pDfd == nullptr)
	{
		if (tex == nullptr && ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetDfdSize: tex is null");
		return 0;
	}
	return tex->pDfd[0];
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetOrientation(
	const ktxTexture2* tex,
	ktxOrientationX* x,
	ktxOrientationY* y,
	ktxOrientationZ* z)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetOrientation: tex is null");
		return KTX_INVALID_VALUE;
	}
	if (x != nullptr)
	{
		*x = tex->orientation.x;
	}
	if (y != nullptr)
	{
		*y = tex->orientation.y;
	}
	if (z != nullptr)
	{
		*z = tex->orientation.z;
	}
	return KTX_SUCCESS;
}

API_EXPORT KTX_error_code ris_ktxGetFormatInfo(VkFormat vkFormat, ris_ktxFormatInfo* outInfo)
{
	if (outInfo == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxGetFormatInfo: outInfo is null");
		return KTX_INVALID_VALUE;
	}
	if (vkFormat == VK_FORMAT_UNDEFINED)
	{
		// ktxTexture2_Create would read the DFD from createInfo instead, which we don't have.
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxGetFormatInfo: vkFormat is VK_FORMAT_UNDEFINED");
		return KTX_INVALID_VALUE;
	}

	// Let libktx build the DFD for the format, then read the block layout from it.
	ktxTextureCreateInfo createInfo = {};
	createInfo.vkFormat = vkFormat;
	createInfo.baseWidth = 1;
	createInfo.baseHeight = 1;
	createInfo.baseDepth = 1;
	createInfo.numDimensions = 2;
	createInfo.numLevels = 1;
	createInfo.numLayers = 1;
	createInfo.numFaces = 1;

	ktxTexture2* tex = nullptr;
	KTX_error_code result = ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_NO_STORAGE, &tex);
	if (result != KTX_SUCCESS)
	{
		return result;
	}

	const uint32_t* bdb = tex->pDfd + 1;
	outInfo->blockWidth = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION0) + 1;
	outInfo->blockHeight = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION1) + 1;
	outInfo->blockDepth = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION2) + 1;
	outInfo->bytesPerBlock = KHR_DFDVAL(bdb, BYTESPLANE0);

	ktxTexture2_Destroy(tex);
	return KTX_SUCCESS;
}

#pragma endregion

// ---------------------------------------------------------------------------
// Key-Value Metadata
// ---------------------------------------------------------------------------
#pragma region Key_Value_Metadata

API_EXPORT KTX_error_code ris_ktxTexture2_AddKVPair(
	ktxTexture2* tex,
	const char* key,
	uint32_t valueLen,
	const void* value)
{
	if (tex == nullptr || key == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_AddKVPair: tex or key is null");
		return KTX_INVALID_VALUE;
	}
	return ktxHashList_AddKVPair(&tex->kvDataHead, key, valueLen, value);
}

API_EXPORT KTX_error_code ris_ktxTexture2_AddKVPairString(
	ktxTexture2* tex,
	const char* key,
	const char* value)
{
	if (tex == nullptr || key == nullptr || value == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_AddKVPairString: tex, key or value is null");
		return KTX_INVALID_VALUE;
	}
	// KTX2 string values include the trailing NUL.
	const uint32_t valueLen = static_cast<uint32_t>(strlen(value) + 1);
	return ktxHashList_AddKVPair(&tex->kvDataHead, key, valueLen, value);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeleteKVPair(ktxTexture2* tex, const char* key)
{
	if (tex == nullptr || key == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_DeleteKVPair: tex or key is null");
		return KTX_INVALID_VALUE;
	}
	return ktxHashList_DeleteKVPair(&tex->kvDataHead, key);
}

API_EXPORT KTX_error_code ris_ktxTexture2_FindValue(
	ktxTexture2* tex,
	const char* key,
	uint32_t* valueLen,
	void** value)
{
	if (tex == nullptr || key == nullptr || valueLen == nullptr || value == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_FindValue: tex, key, valueLen or value is null");
		return KTX_INVALID_VALUE;
	}
	unsigned int len = 0;
	void* ptr = nullptr;
	const KTX_error_code result = ktxHashList_FindValue(&tex->kvDataHead, key, &len, &ptr);
	if (result == KTX_SUCCESS)
	{
		*valueLen = len;
		*value = ptr;
	}
	return result;
}

API_EXPORT uint32_t ris_ktxTexture2_GetKVPairCount(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetKVPairCount: tex is null");
		return 0;
	}
	uint32_t count = 0;
	for (ktxHashListEntry* entry = tex->kvDataHead; entry != nullptr; entry = ktxHashList_Next(entry))
	{
		++count;
	}
	return count;
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetKVPair(
	const ktxTexture2* tex,
	uint32_t index,
	const char** key,
	uint32_t* keyLen,
	const void** value,
	uint32_t* valueLen)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetKVPair: tex is null");
		return KTX_INVALID_VALUE;
	}
	uint32_t i = 0;
	for (ktxHashListEntry* entry = tex->kvDataHead; entry != nullptr; entry = ktxHashList_Next(entry), ++i)
	{
		if (i != index)
		{
			continue;
		}
		unsigned int klen = 0;
		char* kptr = nullptr;
		unsigned int vlen = 0;
		void* vptr = nullptr;
		KTX_error_code result = ktxHashListEntry_GetKey(entry, &klen, &kptr);
		if (result != KTX_SUCCESS)
		{
			return result;
		}
		result = ktxHashListEntry_GetValue(entry, &vlen, &vptr);
		if (result != KTX_SUCCESS)
		{
			return result;
		}
		if (key != nullptr)
		{
			*key = kptr;
		}
		if (keyLen != nullptr)
		{
			*keyLen = klen;
		}
		if (value != nullptr)
		{
			*value = vptr;
		}
		if (valueLen != nullptr)
		{
			*valueLen = vlen;
		}
		return KTX_SUCCESS;
	}
	return KTX_INVALID_VALUE;
}

API_EXPORT uint8_t* ris_ktxTexture2_GetKVData(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetKVData: tex is null");
		return nullptr;
	}
	return tex->kvData;
}

API_EXPORT uint32_t ris_ktxTexture2_GetKVDataLen(const ktxTexture2* tex)
{
	if (tex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GetKVDataLen: tex is null");
		return 0;
	}
	return tex->kvDataLen;
}

#pragma endregion

// ---------------------------------------------------------------------------
// OpenGL Upload
// ---------------------------------------------------------------------------
#pragma region OpenGL_Upload

API_EXPORT KTX_error_code ris_ktxLoadOpenGL(PFNGLGETPROCADDRESS pfnGLGetProcAddress)
{
	return ktxLoadOpenGL(pfnGLGetProcAddress);
}

API_EXPORT KTX_error_code ris_ktxTexture2_GLUpload(
	ktxTexture2* tex,
	uint32_t* outTexture,
	uint32_t* outTarget,
	uint32_t* outGlError)
{
	if (tex == nullptr || outTexture == nullptr || outTarget == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_GLUpload: tex, outTexture or outTarget is null");
		return KTX_INVALID_VALUE;
	}
	GLenum glError = 0;
	KTX_error_code result = ktxTexture_GLUpload(ktxTexture(tex), outTexture, outTarget, &glError);
	if (outGlError != nullptr)
	{
		*outGlError = glError;
	}
	return result;
}

#pragma endregion

// ---------------------------------------------------------------------------
// Errors
// ---------------------------------------------------------------------------
#pragma region Errors

API_EXPORT const char* ris_ktxErrorString(KTX_error_code error)
{
	return ktxErrorString(error);
}

#pragma endregion

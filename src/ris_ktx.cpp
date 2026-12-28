// src/ris_ktx.cpp

#include "ris_ktx.hpp"
#include "ris_ktx_logging.hpp"
#include <algorithm>
#include <vector>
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
	ktxTexture2** newTex)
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
	ktxCreateInfo.pDfd = createInfo->pDfd; // Used only if vkFormat is VK_FORMAT_UNDEFINED.
	ktxCreateInfo.glInternalformat = 0; // Ignored when creating a ktxTexture2, as it's used by ktxTexture1, but must be set to 0 to avoid validation errors in ktxTexture2_Create().

	ktxTextureCreateStorageEnum storageAllocationEnum = static_cast<ktxTextureCreateStorageEnum>(storageAllocation);
	return ktxTexture2_Create(&ktxCreateInfo, storageAllocationEnum, newTex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromNamedFile(
	const char* filename,
	ktxTextureCreateFlags createFlags,
	ktxTexture2** newTex)
{
	ris_ktxLogging_MaybeInitFromEnv();
	return ktxTexture2_CreateFromNamedFile(filename, createFlags, newTex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromMemory(
	const uint8_t* bytes,
	size_t size,
	ktxTextureCreateFlags createFlags,
	ktxTexture2** newTex)
{
	ris_ktxLogging_MaybeInitFromEnv();
	if (bytes == nullptr || size == 0 || newTex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_CreateFromMemory: bytes or newTex is null, or size is 0");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_CreateFromMemory(bytes, size, createFlags, newTex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromStdioStream(
	FILE* stdioStream,
	ktxTextureCreateFlags createFlags,
	ktxTexture2** newTex)
{
	ris_ktxLogging_MaybeInitFromEnv();
	if (stdioStream == nullptr || newTex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_CreateFromStdioStream: stdioStream or newTex is null");
		if (newTex != nullptr) *newTex = nullptr;
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_CreateFromStdioStream(stdioStream, createFlags, newTex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateFromStream(
	ktxStream* stream,
	ktxTextureCreateFlags createFlags,
	ktxTexture2** newTex)
{
	ris_ktxLogging_MaybeInitFromEnv();
	if (stream == nullptr || newTex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_CreateFromStream: stream or newTex is null");
		if (newTex != nullptr) *newTex = nullptr;
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_CreateFromStream(stream, createFlags, newTex);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CreateCopy( ktxTexture2 *orig, ktxTexture2 **newTex) {
	return ktxTexture2_CreateCopy(orig, newTex);
}

API_EXPORT void ris_ktxTexture2_Destroy(const ktxTexture2* This)
{
	ktxTexture_Destroy(ktxTexture(This));
}

#pragma endregion

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------
#pragma region File_IO

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToNamedFile(
	const ktxTexture2* This,
	const char* const dstname)
{
	return ktxTexture_WriteToNamedFile(ktxTexture(This), dstname);
}

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToMemory(
	const ktxTexture2* This,
	uint8_t** bytes,
	size_t* size)
{
	if (This == nullptr || bytes == nullptr || size == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WriteToMemory: This, bytes or size is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_WriteToMemory(ktxTexture(This), bytes, size);
}

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToStdioStream(
	ktxTexture2* This,
	FILE* dstsstr)
{
	if (This == nullptr || dstsstr == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WriteToStdioStream: This or dstsstr is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_WriteToStdioStream(This, dstsstr);
}

API_EXPORT KTX_error_code ris_ktxTexture2_WriteToStream(
	ktxTexture2* This,
	ktxStream* dststr)
{
	if (This == nullptr || dststr == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WriteToStream: This or dststr is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_WriteToStream(This, dststr);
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
	ktxTexture2* This,
	uint32_t level,
	uint32_t layer,
	uint32_t faceSlice,
	const uint8_t* src,
	size_t srcSize)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_SetImageFromMemory: This is null");
		return KTX_INVALID_VALUE;
	}

	if (ris_ktxLogging_IsEnabled()) {
		ris_ktxLogDebug("ris_ktxTexture2_SetImageFromMemory: level=%u, layer=%u, faceSlice=%u, src=%p, srcSize=%zu",
			level, layer, faceSlice, static_cast<const void*>(src), srcSize);
	}

	return ktxTexture_SetImageFromMemory(ktxTexture(This), level, layer, faceSlice, src, srcSize);
}

API_EXPORT KTX_error_code ris_ktxTexture2_SetImageFromStdioStream(
	ktxTexture2* This,
	uint32_t level,
	uint32_t layer,
	uint32_t faceSlice,
	FILE* src,
	size_t srcSize)
{
	if (This == nullptr || src == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_SetImageFromStdioStream: This or src is null");
		return KTX_INVALID_VALUE;
	}

	if (ris_ktxLogging_IsEnabled()) {
		ris_ktxLogDebug("ris_ktxTexture2_SetImageFromStdioStream: level=%u, layer=%u, faceSlice=%u, src=%p, srcSize=%zu",
			level, layer, faceSlice, static_cast<const void*>(src), srcSize);
	}

	return ktxTexture_SetImageFromStdioStream(ktxTexture(This), level, layer, faceSlice, src, srcSize);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressBasis(ktxTexture2* This, uint32_t quality)
{
	return ktxTexture2_CompressBasis(This, quality);	
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressBasisEx(
	ktxTexture2* This,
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
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
	// Single-threaded WASM build: libktx aborts when it tries to start worker threads.
	ktxParams.threadCount = 1;
#endif
	ktxParams.maxEndpoints = params->maxEndpoints;
	ktxParams.endpointRDOThreshold = params->endpointRDOThreshold;
	ktxParams.maxSelectors = params->maxSelectors;
	ktxParams.selectorRDOThreshold = params->selectorRDOThreshold;
	ktxParams.noEndpointRDO = params->noEndpointRDO ? KTX_TRUE : KTX_FALSE;
	ktxParams.noSelectorRDO = params->noSelectorRDO ? KTX_TRUE : KTX_FALSE;
	ktxParams.separateRGToRGB_A = params->separateRGToRGB_A ? KTX_TRUE : KTX_FALSE;
	ktxParams.preSwizzle = params->preSwizzle ? KTX_TRUE : KTX_FALSE;
	ktxParams.uastcRDO = params->uastcRDO ? KTX_TRUE : KTX_FALSE;
	ktxParams.uastcRDOQualityScalar = params->uastcRDOQualityScalar;
	ktxParams.uastcRDODictSize = params->uastcRDODictSize;
	ktxParams.uastcRDOMaxSmoothBlockErrorScale = params->uastcRDOMaxSmoothBlockErrorScale;
	ktxParams.uastcRDOMaxSmoothBlockStdDev = params->uastcRDOMaxSmoothBlockStdDev;
	ktxParams.uastcRDODontFavorSimplerModes = params->uastcRDODontFavorSimplerModes ? KTX_TRUE : KTX_FALSE;
	ktxParams.uastcRDONoMultithreading = params->uastcRDONoMultithreading ? KTX_TRUE : KTX_FALSE;
	for (int i = 0; i < 4; ++i) {
		ktxParams.inputSwizzle[i] = params->inputSwizzle[i];
	}
	ktxParams.verbose = params->verbose;
	ktxParams.noSSE = params->noSSE ? KTX_TRUE : KTX_FALSE;

	if (ris_ktxLogging_IsEnabled()) {
		char swizzle[5] = { params->inputSwizzle[0], params->inputSwizzle[1],
		                    params->inputSwizzle[2], params->inputSwizzle[3], '\0' };
		ris_ktxLogDebug("ris_ktxTexture2_CompressBasisEx: uastc=%u, quality=%u, compression=%u, uastcRDO=%u, uastcRDOQualityScalar=%f, inputSwizzle=\"%s\", verbose=%u",
			params->uastc, params->qualityLevel, params->compressionLevel,
			params->uastcRDO, static_cast<double>(params->uastcRDOQualityScalar), swizzle, params->verbose);
	}

	return ktxTexture2_CompressBasisEx(This, &ktxParams);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressAstc(ktxTexture2* This, uint32_t quality) {
	return ktxTexture2_CompressAstc(This, quality);
}

API_EXPORT KTX_error_code ris_ktxTexture2_CompressAstcEx(ktxTexture2* This, ris_ktxAstcParams* params) {
	ktxAstcParams ktxParams = {0};
	ktxParams.structSize = sizeof(ktxParams);
	ktxParams.qualityLevel = params->qualityLevel;
	ktxParams.blockDimension = params->blockDimension;
	ktxParams.mode = params->mode;
	ktxParams.normalMap = params->normalMap ? KTX_TRUE : KTX_FALSE;
	ktxParams.perceptual = params->perceptual ? KTX_TRUE : KTX_FALSE;
	ktxParams.threadCount = params->threadCount > 0 ? params->threadCount : 1;
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
	// Single-threaded WASM build: libktx aborts when it tries to start worker threads.
	ktxParams.threadCount = 1;
#endif
	for (int i = 0; i < 4; ++i) {
		ktxParams.inputSwizzle[i] = params->inputSwizzle[i];
	}
	ktxParams.verbose = params->verbose;

	if (ris_ktxLogging_IsEnabled()) {
		char swizzle[5] = { params->inputSwizzle[0], params->inputSwizzle[1],
							params->inputSwizzle[2], params->inputSwizzle[3], '\0' };
		ris_ktxLogDebug("ris_ktxTexture2_CompressAstcEx: quality=%u, blockDimension=%u, inputSwizzle=\"%s\", verbose=%u",
		 static_cast<uint32_t>(params->qualityLevel), static_cast<uint32_t>(params->blockDimension), swizzle, params->verbose);
	}

	return ktxTexture2_CompressAstcEx(This, &ktxParams);
}

API_EXPORT KTX_error_code ris_ktxTexture2_TranscodeBasis(
	ktxTexture2* This,
	ktx_transcode_fmt_e fmt,
	ktx_transcode_flags transcodeFlags)
{
	return ktxTexture2_TranscodeBasis(This, fmt, transcodeFlags);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DecodeAstc(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_DecodeAstc: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_DecodeAstc(This);
}

static bool isSupportedCompactFormat(VkFormat vkFormat)
{
	return vkFormat == VK_FORMAT_R4G4B4A4_UNORM_PACK16
		|| vkFormat == VK_FORMAT_R5G6B5_UNORM_PACK16
		|| vkFormat == VK_FORMAT_R5G5B5A1_UNORM_PACK16;
}

static void packCompactPixels(const uint8_t* src, size_t srcSize, VkFormat vkFormat, uint8_t* dst)
{
	for (size_t i = 0, j = 0; i < srcSize; i += 4, j += 2)
	{
		const uint16_t r = src[i];
		const uint16_t g = src[i + 1];
		const uint16_t b = src[i + 2];
		const uint16_t a = src[i + 3];
		uint16_t pixel = 0;
		if (vkFormat == VK_FORMAT_R4G4B4A4_UNORM_PACK16)
		{
			pixel = static_cast<uint16_t>(((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4));
		}
		else if (vkFormat == VK_FORMAT_R5G6B5_UNORM_PACK16)
		{
			pixel = static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
		}
		else
		{
			pixel = static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (a >> 7));
		}
		dst[j] = static_cast<uint8_t>(pixel & 0xFFu);
		dst[j + 1] = static_cast<uint8_t>(pixel >> 8);
	}
}

API_EXPORT KTX_error_code ris_ktxTexture2_ConvertCompact(
	ktxTexture2* This,
	VkFormat vkFormat,
	ktxTexture2** newTex)
{
	if (This == nullptr || newTex == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: This or newTex is null");
		return KTX_INVALID_VALUE;
	}
	*newTex = nullptr;

	if (!isSupportedCompactFormat(vkFormat))
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: unsupported target VkFormat %u", static_cast<uint32_t>(vkFormat));
		return KTX_INVALID_VALUE;
	}
	if (ktxTexture2_NeedsTranscoding(This))
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: texture holds Basis Universal data; call ris_ktxTexture2_TranscodeBasis first");
		return KTX_INVALID_OPERATION;
	}
	if (This->supercompressionScheme != KTX_SS_NONE)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: texture is supercompressed");
		return KTX_INVALID_OPERATION;
	}
	if (This->vkFormat != VK_FORMAT_R8G8B8A8_UNORM && This->vkFormat != VK_FORMAT_R8G8B8A8_SRGB)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: source format must be RGBA8, got VkFormat %u", static_cast<uint32_t>(This->vkFormat));
		return KTX_INVALID_OPERATION;
	}
	if (This->pData == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: source texture has no image data");
		return KTX_INVALID_OPERATION;
	}

	ktxTextureCreateInfo createInfo = {};
	createInfo.vkFormat = vkFormat;
	createInfo.baseWidth = This->baseWidth;
	createInfo.baseHeight = This->baseHeight;
	createInfo.baseDepth = This->baseDepth > 0 ? This->baseDepth : 1;
	createInfo.numDimensions = This->numDimensions;
	createInfo.numLevels = This->numLevels > 0 ? This->numLevels : 1;
	createInfo.numLayers = This->isArray ? std::max(1u, This->numLayers) : 1;
	createInfo.numFaces = This->isCubemap ? std::max(1u, This->numFaces) : 1;
	createInfo.isArray = This->isArray;
	createInfo.generateMipmaps = KTX_FALSE;

	ktxTexture2* dest = nullptr;
	KTX_error_code result = ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &dest);
	if (result != KTX_SUCCESS)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: ktxTexture2_Create failed: %s", ktxErrorString(result));
		return result;
	}

	const uint32_t levels = createInfo.numLevels;
	const uint32_t layers = createInfo.numLayers;
	for (uint32_t level = 0; level < levels; ++level)
	{
		const size_t imageSize = ktxTexture_GetImageSize(ktxTexture(This), level);
		if (imageSize % 4 != 0)
		{
			ktxTexture2_Destroy(dest);
			if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: level %u image size %zu is not a multiple of 4", level, imageSize);
			return KTX_INVALID_OPERATION;
		}

		std::vector<uint8_t> packed(imageSize / 2);
		const uint32_t slices = This->isCubemap ? createInfo.numFaces : std::max(1u, createInfo.baseDepth >> level);
		for (uint32_t layer = 0; layer < layers; ++layer)
		{
			for (uint32_t faceSlice = 0; faceSlice < slices; ++faceSlice)
			{
				size_t offset = 0;
				result = ktxTexture_GetImageOffset(ktxTexture(This), level, layer, faceSlice, &offset);
				if (result != KTX_SUCCESS)
				{
					ktxTexture2_Destroy(dest);
					return result;
				}
				if (offset + imageSize > This->dataSize)
				{
					ktxTexture2_Destroy(dest);
					if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_ConvertCompact: source image out of bounds");
					return KTX_INVALID_OPERATION;
				}
				packCompactPixels(This->pData + offset, imageSize, vkFormat, packed.data());
				result = ktxTexture_SetImageFromMemory(ktxTexture(dest), level, layer, faceSlice, packed.data(), packed.size());
				if (result != KTX_SUCCESS)
				{
					ktxTexture2_Destroy(dest);
					return result;
				}
			}
		}
	}

	for (ktxHashListEntry* entry = This->kvDataHead; entry != nullptr; entry = ktxHashList_Next(entry))
	{
		unsigned int keyLen = 0;
		char* key = nullptr;
		unsigned int valueLen = 0;
		void* value = nullptr;
		result = ktxHashListEntry_GetKey(entry, &keyLen, &key);
		if (result == KTX_SUCCESS) result = ktxHashListEntry_GetValue(entry, &valueLen, &value);
		if (result == KTX_SUCCESS) result = ktxHashList_AddKVPair(&dest->kvDataHead, key, valueLen, value);
		if (result != KTX_SUCCESS)
		{
			ktxTexture2_Destroy(dest);
			return result;
		}
	}

	dest->orientation = This->orientation;
	*newTex = dest;
	return KTX_SUCCESS;
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeflateZLIB(ktxTexture2* This, const ktx_uint32_t level) {
	return ktxTexture2_DeflateZLIB(This, level);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeflateZstd(ktxTexture2* This, const ktx_uint32_t level) {
	return ktxTexture2_DeflateZstd(This, level);
}

#pragma endregion

// ---------------------------------------------------------------------------
// Query Helpers
// ---------------------------------------------------------------------------
#pragma region Query_Helpers

API_EXPORT uint32_t ris_ktxTexture2_GetWidth(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetWidth: This is null");
		return 0;
	}
	return This->baseWidth;
}

API_EXPORT uint32_t ris_ktxTexture2_GetHeight(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetHeight: This is null");
		return 0;
	}
	return This->baseHeight;
}

API_EXPORT uint32_t ris_ktxTexture2_GetDepth(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDepth: This is null");
		return 0;
	}
	return This->baseDepth;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumDimensions(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetNumDimensions: This is null");
		return 0;
	}
	return This->numDimensions;
}

API_EXPORT uint32_t ris_ktxTexture2_IsCompressed(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IsCompressed: This is null");
		return 0;
	}
	return This->isCompressed ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetGenerateMipmaps(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetGenerateMipmaps: This is null");
		return 0;
	}
	return This->generateMipmaps ? 1 : 0;
}

API_EXPORT size_t ris_ktxTexture2_GetDataSize(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDataSize: This is null");
		return 0;
	}
	return This->dataSize;
}

API_EXPORT size_t ris_ktxTexture2_GetDataSizeUncompressed(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDataSizeUncompressed: This is null");
		return 0;
	}
	return ktxTexture_GetDataSizeUncompressed(ktxTexture(This));
}

API_EXPORT KTX_error_code ris_ktxTexture2_LoadImageData(
	ktxTexture2* This,
	uint8_t* pBuffer,
	size_t bufSize)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_LoadImageData: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_LoadImageData(This, pBuffer, bufSize);
}

API_EXPORT KTX_error_code ris_ktxTexture2_LoadDeflatedImageData(
	ktxTexture2* This,
	uint8_t* pBuffer,
	size_t bufSize)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_LoadDeflatedImageData: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_LoadDeflatedImageData(This, pBuffer, bufSize);
}

API_EXPORT unsigned char* ris_ktxTexture2_GetPData(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetPData: This is null");
		return nullptr;
	}
	return This->pData;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumLevels(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetNumLevels: This is null");
		return 0;
	}
	return This->numLevels;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumLayers(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetNumLayers: This is null");
		return 0;
	}
	return This->numLayers;
}

API_EXPORT uint32_t ris_ktxTexture2_IsArray(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IsArray: This is null");
		return 0;
	}
	return This->isArray ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumFaces(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetNumFaces: This is null");
		return 0;
	}
	return This->numFaces;
}

API_EXPORT uint32_t ris_ktxTexture2_IsCubemap(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IsCubemap: This is null");
		return 0;
	}
	return This->isCubemap ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetRowPitch(const ktxTexture2* This, uint32_t level)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetRowPitch: This is null");
		return 0;
	}
	return ktxTexture_GetRowPitch(ktxTexture(This), level);
}

API_EXPORT
uint32_t ris_ktxTexture2_GetElementSize(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetElementSize: This is null");
		return 0;
	}
	return ktxTexture_GetElementSize(ktxTexture(This));
}

API_EXPORT VkFormat ris_ktxTexture2_GetVkFormat(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetVkFormat: This is null");
		return VK_FORMAT_UNDEFINED;
	}
	return static_cast<VkFormat>(This->vkFormat);
}

API_EXPORT uint8_t* ris_ktxTexture2_GetData(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetData: This is null");
		return nullptr;
	}
	return ktxTexture_GetData(ktxTexture(This));
}

API_EXPORT uint32_t ris_ktxTexture2_NeedsTranscoding(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_NeedsTranscoding: This is null");
		return 0;
	}
	return ktxTexture2_NeedsTranscoding(This) == KTX_TRUE ? 1 : 0;
}

API_EXPORT size_t ris_ktxTexture2_GetImageSize(const ktxTexture2* This, uint32_t level)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetImageSize: This is null");
		return 0;
	}
	return ktxTexture_GetImageSize(ktxTexture(This), level);
}

API_EXPORT size_t ris_ktxTexture2_GetLevelSize(const ktxTexture2* This, uint32_t level)
{
	if (This == nullptr || level >= This->numLevels)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetLevelSize: This is null or level is out of range");
		return 0;
	}
	return ktxTexture_GetLevelSize(ktxTexture(This), level);
}

API_EXPORT ktxSupercmpScheme ris_ktxTexture2_GetSupercompressionScheme(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetSupercompressionScheme: This is null");
		return KTX_SS_NONE;
	}
	return This->supercompressionScheme;
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetImageOffset(
	const ktxTexture2* This,
	uint32_t level,
	uint32_t layer,
	uint32_t faceSlice,
	size_t* pOffset)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetImageOffset: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_GetImageOffset(ktxTexture(This), level, layer, faceSlice, pOffset);
}

API_EXPORT khr_df_model_e ris_ktxTexture2_GetColorModel_e(ktxTexture2 *This) {
	return ktxTexture2_GetColorModel_e(This);
}

API_EXPORT khr_df_transfer_e ris_ktxTexture2_GetTransferFunction_e(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetTransferFunction_e: This is null");
		return KHR_DF_TRANSFER_UNSPECIFIED;
	}
	return ktxTexture2_GetTransferFunction_e(This);
}

API_EXPORT khr_df_primaries_e ris_ktxTexture2_GetPrimaries_e(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetPrimaries_e: This is null");
		return KHR_DF_PRIMARIES_UNSPECIFIED;
	}
	return ktxTexture2_GetPrimaries_e(This);
}

API_EXPORT KTX_error_code ris_ktxTexture2_SetTransferFunction(
	ktxTexture2* This,
	khr_df_transfer_e tf)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_SetTransferFunction: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_SetTransferFunction(This, tf);
}

API_EXPORT KTX_error_code ris_ktxTexture2_SetOETF(
	ktxTexture2* This,
	khr_df_transfer_e oetf)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_SetOETF: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_SetOETF(This, oetf);
}

API_EXPORT KTX_error_code ris_ktxTexture2_SetPrimaries(
	ktxTexture2* This,
	khr_df_primaries_e primaries)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_SetPrimaries: This is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture2_SetPrimaries(This, primaries);
}

API_EXPORT uint32_t ris_ktxTexture2_GetPremultipliedAlpha(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetPremultipliedAlpha: This is null");
		return 0;
	}
	return ktxTexture2_GetPremultipliedAlpha(This) ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetNumComponents(ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetNumComponents: This is null");
		return 0;
	}
	return ktxTexture2_GetNumComponents(This);
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetComponentInfo(
	ktxTexture2* This,
	uint32_t* numComponents,
	uint32_t* componentByteLength)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetComponentInfo: This is null");
		return KTX_INVALID_VALUE;
	}
	ktx_uint32_t nc = 0;
	ktx_uint32_t cbl = 0;
	ktxTexture2_GetComponentInfo(This, &nc, &cbl);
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

API_EXPORT uint32_t* ris_ktxTexture2_GetDfd(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDfd: This is null");
		return nullptr;
	}
	return This->pDfd;
}

API_EXPORT uint32_t ris_ktxTexture2_GetDfdSize(const ktxTexture2* This)
{
	if (This == nullptr || This->pDfd == nullptr)
	{
		if (This == nullptr && ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDfdSize: This is null");
		return 0;
	}
	return This->pDfd[0];
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetOrientation(
	const ktxTexture2* This,
	ktxOrientationX* x,
	ktxOrientationY* y,
	ktxOrientationZ* z)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetOrientation: This is null");
		return KTX_INVALID_VALUE;
	}
	if (x != nullptr)
	{
		*x = This->orientation.x;
	}
	if (y != nullptr)
	{
		*y = This->orientation.y;
	}
	if (z != nullptr)
	{
		*z = This->orientation.z;
	}
	return KTX_SUCCESS;
}

API_EXPORT KTX_error_code ris_ktxGetFormatInfo(VkFormat vkFormat, ris_ktxFormatInfo* outInfo)
{
	if (outInfo == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxGetFormatInfo: outInfo is null");
		return KTX_INVALID_VALUE;
	}
	if (vkFormat == VK_FORMAT_UNDEFINED)
	{
		// ktxTexture2_Create would read the DFD from createInfo instead, which we don't have.
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxGetFormatInfo: vkFormat is VK_FORMAT_UNDEFINED");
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
	ktxTexture2* This,
	const char* key,
	uint32_t valueLen,
	const void* value)
{
	if (This == nullptr || key == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_AddKVPair: This or key is null");
		return KTX_INVALID_VALUE;
	}
	return ktxHashList_AddKVPair(&This->kvDataHead, key, valueLen, value);
}

API_EXPORT KTX_error_code ris_ktxTexture2_AddKVPairString(
	ktxTexture2* This,
	const char* key,
	const char* value)
{
	if (This == nullptr || key == nullptr || value == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_AddKVPairString: This, key or value is null");
		return KTX_INVALID_VALUE;
	}
	// KTX2 string values include the trailing NUL.
	const uint32_t valueLen = static_cast<uint32_t>(strlen(value) + 1);
	return ktxHashList_AddKVPair(&This->kvDataHead, key, valueLen, value);
}

API_EXPORT KTX_error_code ris_ktxTexture2_DeleteKVPair(ktxTexture2* This, const char* key)
{
	if (This == nullptr || key == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_DeleteKVPair: This or key is null");
		return KTX_INVALID_VALUE;
	}
	return ktxHashList_DeleteKVPair(&This->kvDataHead, key);
}

API_EXPORT KTX_error_code ris_ktxTexture2_FindValue(
	ktxTexture2* This,
	const char* key,
	uint32_t* pValueLen,
	void** pValue)
{
	if (This == nullptr || key == nullptr || pValueLen == nullptr || pValue == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_FindValue: This, key, pValueLen or pValue is null");
		return KTX_INVALID_VALUE;
	}
	unsigned int len = 0;
	void* ptr = nullptr;
	const KTX_error_code result = ktxHashList_FindValue(&This->kvDataHead, key, &len, &ptr);
	if (result == KTX_SUCCESS)
	{
		*pValueLen = len;
		*pValue = ptr;
	}
	return result;
}

API_EXPORT uint32_t ris_ktxTexture2_GetKVPairCount(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetKVPairCount: This is null");
		return 0;
	}
	uint32_t count = 0;
	for (ktxHashListEntry* entry = This->kvDataHead; entry != nullptr; entry = ktxHashList_Next(entry))
	{
		++count;
	}
	return count;
}

API_EXPORT KTX_error_code ris_ktxTexture2_GetKVPair(
	const ktxTexture2* This,
	uint32_t index,
	const char** key,
	uint32_t* keyLen,
	const void** value,
	uint32_t* valueLen)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetKVPair: This is null");
		return KTX_INVALID_VALUE;
	}
	uint32_t i = 0;
	for (ktxHashListEntry* entry = This->kvDataHead; entry != nullptr; entry = ktxHashList_Next(entry), ++i)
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

API_EXPORT uint8_t* ris_ktxTexture2_GetKVData(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetKVData: This is null");
		return nullptr;
	}
	return This->kvData;
}

API_EXPORT uint32_t ris_ktxTexture2_GetKVDataLen(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetKVDataLen: This is null");
		return 0;
	}
	return This->kvDataLen;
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
	ktxTexture2* This,
	GLuint* pTexture,
	GLenum* pTarget,
	GLenum* pGlerror)
{
	if (This == nullptr || pTexture == nullptr || pTarget == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GLUpload: This, pTexture or pTarget is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_GLUpload(ktxTexture(This), pTexture, pTarget, pGlerror);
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

// ---------------------------------------------------------------------------
// Video
// ---------------------------------------------------------------------------
#pragma region Video

API_EXPORT uint32_t ris_ktxTexture2_IsVideo(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IsVideo: This is null");
		return 0;
	}
	return This->isVideo ? 1 : 0;
}

API_EXPORT uint32_t ris_ktxTexture2_GetDuration(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetDuration: This is null");
		return 0;
	}
	return This->duration;
}

API_EXPORT uint32_t ris_ktxTexture2_GetTimescale(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetTimescale: This is null");
		return 0;
	}
	return This->timescale;
}

API_EXPORT uint32_t ris_ktxTexture2_GetLoopcount(const ktxTexture2* This)
{
	if (This == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_GetLoopcount: This is null");
		return 0;
	}
	return This->loopcount;
}

#pragma endregion

// ---------------------------------------------------------------------------
// Iteration
// ---------------------------------------------------------------------------
#pragma region Iteration

API_EXPORT KTX_error_code ris_ktxTexture2_IterateLevels(
	ktxTexture2* texture,
	PFNKTXITERCB iterCb,
	void* userdata)
{
	if (texture == nullptr || iterCb == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IterateLevels: texture or iterCb is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_IterateLevels(ktxTexture(texture), iterCb, userdata);
}

API_EXPORT KTX_error_code ris_ktxTexture2_IterateLevelFaces(
	ktxTexture2* texture,
	PFNKTXITERCB iterCb,
	void* userdata)
{
	if (texture == nullptr || iterCb == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IterateLevelFaces: texture or iterCb is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_IterateLevelFaces(ktxTexture(texture), iterCb, userdata);
}

API_EXPORT KTX_error_code ris_ktxTexture2_IterateLoadLevelFaces(
	ktxTexture2* texture,
	PFNKTXITERCB iterCb,
	void* userdata)
{
	if (texture == nullptr || iterCb == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_IterateLoadLevelFaces: texture or iterCb is null");
		return KTX_INVALID_VALUE;
	}
	return ktxTexture_IterateLoadLevelFaces(ktxTexture(texture), iterCb, userdata);
}

#pragma endregion

// ---------------------------------------------------------------------------
// Strings
// ---------------------------------------------------------------------------
#pragma region Strings

API_EXPORT const char* ris_ktxSupercompressionSchemeString(ktxSupercmpScheme scheme)
{
	return ktxSupercompressionSchemeString(scheme);
}

API_EXPORT const char* ris_ktxTranscodeFormatString(ktx_transcode_fmt_e format)
{
	return ktxTranscodeFormatString(format);
}

#pragma endregion

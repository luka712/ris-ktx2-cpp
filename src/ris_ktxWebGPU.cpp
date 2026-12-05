// src/ris_ktxWebGPU.cpp

// Only the WGPUProc* typedefs are used, so ris_ktx2 never links against a WebGPU implementation.
#define WGPU_SKIP_DECLARATIONS
#include "ris_ktxWebGPU.hpp"
#include "ris_ktx_logging.hpp"
#include <spdlog/spdlog.h>
#include <algorithm>

static WGPUProcDeviceCreateTexture s_wgpuDeviceCreateTexture = nullptr;
static WGPUProcQueueWriteTexture s_wgpuQueueWriteTexture = nullptr;

static WGPUProc getProc(WGPUProcGetProcAddress getProcAddress, const char* name)
{
	WGPUStringView procName = {};
	procName.data = name;
	procName.length = WGPU_STRLEN;
	return getProcAddress(procName);
}

API_EXPORT KTX_error_code ris_ktxLoadWebGPU(WGPUProcGetProcAddress getProcAddress)
{
	if (getProcAddress == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxLoadWebGPU: getProcAddress is null");
		return KTX_INVALID_VALUE;
	}

	s_wgpuDeviceCreateTexture = reinterpret_cast<WGPUProcDeviceCreateTexture>(getProc(getProcAddress, "wgpuDeviceCreateTexture"));
	s_wgpuQueueWriteTexture = reinterpret_cast<WGPUProcQueueWriteTexture>(getProc(getProcAddress, "wgpuQueueWriteTexture"));
	if (s_wgpuDeviceCreateTexture == nullptr || s_wgpuQueueWriteTexture == nullptr)
	{
		// A failed load leaves nothing loaded, so ris_ktxTexture2_WGPUUpload() cannot call a half-loaded set.
		s_wgpuDeviceCreateTexture = nullptr;
		s_wgpuQueueWriteTexture = nullptr;
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxLoadWebGPU: wgpuDeviceCreateTexture or wgpuQueueWriteTexture not found");
		return KTX_NOT_FOUND;
	}
	return KTX_SUCCESS;
}

API_EXPORT WGPUTextureFormat ris_ktxGetWGPUTextureFormat(VkFormat vkFormat)
{
	switch (vkFormat)
	{
	case VK_FORMAT_R8G8B8A8_UNORM: return WGPUTextureFormat_RGBA8Unorm;
	case VK_FORMAT_R8G8B8A8_SRGB: return WGPUTextureFormat_RGBA8UnormSrgb;

	case VK_FORMAT_BC1_RGB_UNORM_BLOCK: return WGPUTextureFormat_BC1RGBAUnorm;
	case VK_FORMAT_BC1_RGB_SRGB_BLOCK: return WGPUTextureFormat_BC1RGBAUnormSrgb;
	case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: return WGPUTextureFormat_BC1RGBAUnorm;
	case VK_FORMAT_BC1_RGBA_SRGB_BLOCK: return WGPUTextureFormat_BC1RGBAUnormSrgb;
	case VK_FORMAT_BC2_UNORM_BLOCK: return WGPUTextureFormat_BC2RGBAUnorm;
	case VK_FORMAT_BC2_SRGB_BLOCK: return WGPUTextureFormat_BC2RGBAUnormSrgb;
	case VK_FORMAT_BC3_UNORM_BLOCK: return WGPUTextureFormat_BC3RGBAUnorm;
	case VK_FORMAT_BC3_SRGB_BLOCK: return WGPUTextureFormat_BC3RGBAUnormSrgb;
	case VK_FORMAT_BC4_UNORM_BLOCK: return WGPUTextureFormat_BC4RUnorm;
	case VK_FORMAT_BC4_SNORM_BLOCK: return WGPUTextureFormat_BC4RSnorm;
	case VK_FORMAT_BC5_UNORM_BLOCK: return WGPUTextureFormat_BC5RGUnorm;
	case VK_FORMAT_BC5_SNORM_BLOCK: return WGPUTextureFormat_BC5RGSnorm;
	case VK_FORMAT_BC6H_UFLOAT_BLOCK: return WGPUTextureFormat_BC6HRGBUfloat;
	case VK_FORMAT_BC6H_SFLOAT_BLOCK: return WGPUTextureFormat_BC6HRGBFloat;
	case VK_FORMAT_BC7_UNORM_BLOCK: return WGPUTextureFormat_BC7RGBAUnorm;
	case VK_FORMAT_BC7_SRGB_BLOCK: return WGPUTextureFormat_BC7RGBAUnormSrgb;

	case VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK: return WGPUTextureFormat_ETC2RGB8Unorm;
	case VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK: return WGPUTextureFormat_ETC2RGB8UnormSrgb;
	case VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK: return WGPUTextureFormat_ETC2RGB8A1Unorm;
	case VK_FORMAT_ETC2_R8G8B8A1_SRGB_BLOCK: return WGPUTextureFormat_ETC2RGB8A1UnormSrgb;
	case VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK: return WGPUTextureFormat_ETC2RGBA8Unorm;
	case VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK: return WGPUTextureFormat_ETC2RGBA8UnormSrgb;
	case VK_FORMAT_EAC_R11_UNORM_BLOCK: return WGPUTextureFormat_EACR11Unorm;
	case VK_FORMAT_EAC_R11_SNORM_BLOCK: return WGPUTextureFormat_EACR11Snorm;
	case VK_FORMAT_EAC_R11G11_UNORM_BLOCK: return WGPUTextureFormat_EACRG11Unorm;
	case VK_FORMAT_EAC_R11G11_SNORM_BLOCK: return WGPUTextureFormat_EACRG11Snorm;

	case VK_FORMAT_ASTC_4x4_UNORM_BLOCK: return WGPUTextureFormat_ASTC4x4Unorm;
	case VK_FORMAT_ASTC_4x4_SRGB_BLOCK: return WGPUTextureFormat_ASTC4x4UnormSrgb;
	case VK_FORMAT_ASTC_5x4_UNORM_BLOCK: return WGPUTextureFormat_ASTC5x4Unorm;
	case VK_FORMAT_ASTC_5x4_SRGB_BLOCK: return WGPUTextureFormat_ASTC5x4UnormSrgb;
	case VK_FORMAT_ASTC_5x5_UNORM_BLOCK: return WGPUTextureFormat_ASTC5x5Unorm;
	case VK_FORMAT_ASTC_5x5_SRGB_BLOCK: return WGPUTextureFormat_ASTC5x5UnormSrgb;
	case VK_FORMAT_ASTC_6x5_UNORM_BLOCK: return WGPUTextureFormat_ASTC6x5Unorm;
	case VK_FORMAT_ASTC_6x5_SRGB_BLOCK: return WGPUTextureFormat_ASTC6x5UnormSrgb;
	case VK_FORMAT_ASTC_6x6_UNORM_BLOCK: return WGPUTextureFormat_ASTC6x6Unorm;
	case VK_FORMAT_ASTC_6x6_SRGB_BLOCK: return WGPUTextureFormat_ASTC6x6UnormSrgb;
	case VK_FORMAT_ASTC_8x5_UNORM_BLOCK: return WGPUTextureFormat_ASTC8x5Unorm;
	case VK_FORMAT_ASTC_8x5_SRGB_BLOCK: return WGPUTextureFormat_ASTC8x5UnormSrgb;
	case VK_FORMAT_ASTC_8x6_UNORM_BLOCK: return WGPUTextureFormat_ASTC8x6Unorm;
	case VK_FORMAT_ASTC_8x6_SRGB_BLOCK: return WGPUTextureFormat_ASTC8x6UnormSrgb;
	case VK_FORMAT_ASTC_8x8_UNORM_BLOCK: return WGPUTextureFormat_ASTC8x8Unorm;
	case VK_FORMAT_ASTC_8x8_SRGB_BLOCK: return WGPUTextureFormat_ASTC8x8UnormSrgb;
	case VK_FORMAT_ASTC_10x5_UNORM_BLOCK: return WGPUTextureFormat_ASTC10x5Unorm;
	case VK_FORMAT_ASTC_10x5_SRGB_BLOCK: return WGPUTextureFormat_ASTC10x5UnormSrgb;
	case VK_FORMAT_ASTC_10x6_UNORM_BLOCK: return WGPUTextureFormat_ASTC10x6Unorm;
	case VK_FORMAT_ASTC_10x6_SRGB_BLOCK: return WGPUTextureFormat_ASTC10x6UnormSrgb;
	case VK_FORMAT_ASTC_10x8_UNORM_BLOCK: return WGPUTextureFormat_ASTC10x8Unorm;
	case VK_FORMAT_ASTC_10x8_SRGB_BLOCK: return WGPUTextureFormat_ASTC10x8UnormSrgb;
	case VK_FORMAT_ASTC_10x10_UNORM_BLOCK: return WGPUTextureFormat_ASTC10x10Unorm;
	case VK_FORMAT_ASTC_10x10_SRGB_BLOCK: return WGPUTextureFormat_ASTC10x10UnormSrgb;
	case VK_FORMAT_ASTC_12x10_UNORM_BLOCK: return WGPUTextureFormat_ASTC12x10Unorm;
	case VK_FORMAT_ASTC_12x10_SRGB_BLOCK: return WGPUTextureFormat_ASTC12x10UnormSrgb;
	case VK_FORMAT_ASTC_12x12_UNORM_BLOCK: return WGPUTextureFormat_ASTC12x12Unorm;
	case VK_FORMAT_ASTC_12x12_SRGB_BLOCK: return WGPUTextureFormat_ASTC12x12UnormSrgb;

	default: return WGPUTextureFormat_Undefined;
	}
}

API_EXPORT KTX_error_code ris_ktxTexture2_WGPUUpload(
	ktxTexture2* tex,
	WGPUDevice device,
	WGPUQueue queue,
	WGPUTextureUsage usage,
	WGPUTexture* outTexture)
{
	if (tex == nullptr || device == nullptr || queue == nullptr || outTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: tex, device, queue or outTexture is null");
		return KTX_INVALID_VALUE;
	}
	if (s_wgpuDeviceCreateTexture == nullptr || s_wgpuQueueWriteTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: call ris_ktxLoadWebGPU first");
		return KTX_INVALID_OPERATION;
	}
	if (ktxTexture2_NeedsTranscoding(tex))
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: texture needs transcoding first");
		return KTX_INVALID_OPERATION;
	}
	if (tex->supercompressionScheme != KTX_SS_NONE)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: texture is supercompressed");
		return KTX_INVALID_OPERATION;
	}
	if (tex->numDimensions != 2)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: only 2D textures are supported");
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}
	if (tex->isCubemap && (tex->isArray || tex->numLayers > 1))
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: cube arrays are not supported");
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}
	WGPUTextureFormat format = ris_ktxGetWGPUTextureFormat(static_cast<VkFormat>(tex->vkFormat));
	if (format == WGPUTextureFormat_Undefined)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: vkFormat {} has no WebGPU format", tex->vkFormat);
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}

	// Block layout from the DFD (1x1 texel blocks for uncompressed formats).
	const uint32_t* bdb = tex->pDfd + 1;
	uint32_t blockWidth = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION0) + 1;
	uint32_t blockHeight = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION1) + 1;
	uint32_t bytesPerBlock = KHR_DFDVAL(bdb, BYTESPLANE0);
	if (tex->baseWidth % blockWidth != 0 || tex->baseHeight % blockHeight != 0)
	{
		// WebGPU requires the size of a block-compressed texture to be a multiple of the block size.
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: size {}x{} is not a multiple of the {}x{} block size", tex->baseWidth, tex->baseHeight, blockWidth, blockHeight);
		return KTX_INVALID_OPERATION;
	}

	if (tex->pData == nullptr)
	{
		KTX_error_code result = ktxTexture_LoadImageData(ktxTexture(tex), nullptr, 0);
		if (result != KTX_SUCCESS)
		{
			return result;
		}
	}

	const uint32_t isCubemap = tex->isCubemap ? 1u : 0u;
	uint32_t numImages = isCubemap ? 6u : tex->numLayers * tex->numFaces;

	WGPUTextureBindingViewDimension bindingViewDimension = WGPU_TEXTURE_BINDING_VIEW_DIMENSION_INIT;
	WGPUTextureDescriptor descriptor = {};
	descriptor.usage = (usage == 0 ? WGPUTextureUsage_TextureBinding : usage) | WGPUTextureUsage_CopyDst;
	descriptor.dimension = WGPUTextureDimension_2D;
	descriptor.size.width = tex->baseWidth;
	descriptor.size.height = tex->baseHeight;
	descriptor.size.depthOrArrayLayers = numImages;
	descriptor.format = format;
	descriptor.mipLevelCount = tex->numLevels;
	descriptor.sampleCount = 1;
	descriptor.label.length = WGPU_STRLEN;
	if (isCubemap)
	{
		// Without this the texture is a 2D array with 6 layers, which cannot be sampled as a cube.
		bindingViewDimension.textureBindingViewDimension = WGPUTextureViewDimension_Cube;
		descriptor.nextInChain = &bindingViewDimension.chain;
	}

	WGPUTexture texture = s_wgpuDeviceCreateTexture(device, &descriptor);
	if (texture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) spdlog::error("ris_ktxTexture2_WGPUUpload: wgpuDeviceCreateTexture returned null");
		return KTX_INVALID_OPERATION;
	}

	// 2D and 2D-array: KTX2 stores the images of a level (layers, then faces) one after another, so each level is one write.
	// Cube maps: write each face separately at origin.z = face (+X, -X, +Y, -Y, +Z, -Z).
	for (uint32_t level = 0; level < tex->numLevels; ++level)
	{
		uint32_t blocksWide = (std::max(1u, tex->baseWidth >> level) + blockWidth - 1) / blockWidth;
		uint32_t blocksHigh = (std::max(1u, tex->baseHeight >> level) + blockHeight - 1) / blockHeight;

		WGPUTexelCopyBufferLayout layout = {};
		layout.offset = 0;
		layout.bytesPerRow = blocksWide * bytesPerBlock;
		layout.rowsPerImage = blocksHigh;

		// Copy the physical (block-aligned) size of the level, as WebGPU requires for compressed formats.
		WGPUExtent3D writeSize = {};
		writeSize.width = blocksWide * blockWidth;
		writeSize.height = blocksHigh * blockHeight;
		writeSize.depthOrArrayLayers = isCubemap ? 1u : numImages;

		const uint32_t faceCount = isCubemap ? 6u : 1u;
		for (uint32_t face = 0; face < faceCount; ++face)
		{
			ktx_size_t offset = 0;
			ktxTexture_GetImageOffset(ktxTexture(tex), level, 0, face, &offset);
			size_t writeBytes = static_cast<size_t>(ktxTexture_GetImageSize(ktxTexture(tex), level)) * writeSize.depthOrArrayLayers;

			WGPUTexelCopyTextureInfo destination = {};
			destination.texture = texture;
			destination.mipLevel = level;
			destination.origin.z = face;
			destination.aspect = WGPUTextureAspect_All;

			s_wgpuQueueWriteTexture(queue, &destination, tex->pData + offset, writeBytes, &layout, &writeSize);
		}
	}

	*outTexture = texture;
	return KTX_SUCCESS;
}

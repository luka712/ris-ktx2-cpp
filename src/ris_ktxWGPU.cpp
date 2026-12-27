// src/ris_ktxWGPU.cpp

// Only the WGPUProc* typedefs are used, so ris_ktx2 never links against a WebGPU implementation.
// On Emscripten, emdawnwebgpu links the wgpu* functions directly, so their declarations are needed.
#ifndef __EMSCRIPTEN__
#define WGPU_SKIP_DECLARATIONS
#endif
#include "ris_ktxWGPU.hpp"
#include "ris_ktx_logging.hpp"
#include <algorithm>

#ifdef __EMSCRIPTEN__
// emdawnwebgpu provides wgpuDeviceCreateTexture and wgpuQueueWriteTexture at link time,
// so no ris_ktxLoadWGPU() call is needed before ris_ktxTexture2_WGPUUpload().
static WGPUProcDeviceCreateTexture s_wgpuDeviceCreateTexture = wgpuDeviceCreateTexture;
static WGPUProcQueueWriteTexture s_wgpuQueueWriteTexture = wgpuQueueWriteTexture;
#else
static WGPUProcDeviceCreateTexture s_wgpuDeviceCreateTexture = nullptr;
static WGPUProcQueueWriteTexture s_wgpuQueueWriteTexture = nullptr;
#endif

static WGPUProc getProc(WGPUProcGetProcAddress getProcAddress, const char* name)
{
	WGPUStringView procName = {};
	procName.data = name;
	procName.length = WGPU_STRLEN;
	return getProcAddress(procName);
}

API_EXPORT KTX_error_code ris_ktxLoadWGPU(WGPUProcGetProcAddress getProcAddress)
{
	if (getProcAddress == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxLoadWGPU: getProcAddress is null");
		return KTX_INVALID_VALUE;
	}

	s_wgpuDeviceCreateTexture = reinterpret_cast<WGPUProcDeviceCreateTexture>(getProc(getProcAddress, "wgpuDeviceCreateTexture"));
	s_wgpuQueueWriteTexture = reinterpret_cast<WGPUProcQueueWriteTexture>(getProc(getProcAddress, "wgpuQueueWriteTexture"));
	if (s_wgpuDeviceCreateTexture == nullptr || s_wgpuQueueWriteTexture == nullptr)
	{
		// A failed load leaves nothing loaded, so ris_ktxTexture2_WGPUUpload() cannot call a half-loaded set.
		s_wgpuDeviceCreateTexture = nullptr;
		s_wgpuQueueWriteTexture = nullptr;
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxLoadWGPU: wgpuDeviceCreateTexture or wgpuQueueWriteTexture not found");
		return KTX_NOT_FOUND;
	}
	return KTX_SUCCESS;
}

API_EXPORT WGPUTextureFormat ris_ktxGetWGPUTextureFormat(VkFormat vkFormat)
{
	switch (vkFormat)
	{
	case VK_FORMAT_R8_UNORM: return WGPUTextureFormat_R8Unorm;
	case VK_FORMAT_R8_SNORM: return WGPUTextureFormat_R8Snorm;
	case VK_FORMAT_R8_UINT: return WGPUTextureFormat_R8Uint;
	case VK_FORMAT_R8_SINT: return WGPUTextureFormat_R8Sint;
	case VK_FORMAT_R8G8_UNORM: return WGPUTextureFormat_RG8Unorm;
	case VK_FORMAT_R8G8_SNORM: return WGPUTextureFormat_RG8Snorm;
	case VK_FORMAT_R8G8_UINT: return WGPUTextureFormat_RG8Uint;
	case VK_FORMAT_R8G8_SINT: return WGPUTextureFormat_RG8Sint;

	case VK_FORMAT_R8G8B8A8_UNORM: return WGPUTextureFormat_RGBA8Unorm;
	case VK_FORMAT_R8G8B8A8_SRGB: return WGPUTextureFormat_RGBA8UnormSrgb;
	case VK_FORMAT_B8G8R8A8_UNORM: return WGPUTextureFormat_BGRA8Unorm;
	case VK_FORMAT_B8G8R8A8_SRGB: return WGPUTextureFormat_BGRA8UnormSrgb;
	case VK_FORMAT_A8B8G8R8_UNORM_PACK32: return WGPUTextureFormat_RGBA8Unorm;
	case VK_FORMAT_A8B8G8R8_SRGB_PACK32: return WGPUTextureFormat_RGBA8UnormSrgb;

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
	ktxTexture2* This,
	WGPUDevice device,
	WGPUQueue queue,
	WGPUTextureUsage usage,
	WGPUTexture* pTexture)
{
	if (This == nullptr || device == nullptr || queue == nullptr || pTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: This, device, queue or pTexture is null");
		return KTX_INVALID_VALUE;
	}
	if (s_wgpuDeviceCreateTexture == nullptr || s_wgpuQueueWriteTexture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: call ris_ktxLoadWGPU first");
		return KTX_INVALID_OPERATION;
	}
	if (ktxTexture2_NeedsTranscoding(This))
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: texture needs transcoding first");
		return KTX_INVALID_OPERATION;
	}
	if (This->supercompressionScheme != KTX_SS_NONE)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: texture is supercompressed");
		return KTX_INVALID_OPERATION;
	}
	if (This->numDimensions < 1 || This->numDimensions > 3)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: unsupported number of dimensions %u", This->numDimensions);
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}
	const bool is1D = This->numDimensions == 1;
	const bool is3D = This->numDimensions == 3;
	const bool isCubemap = This->isCubemap;
	const bool isCubeArray = isCubemap && (This->isArray || This->numLayers > 1);
	if (is1D && (This->isArray || This->numLayers > 1))
	{
		// WebGPU has no 1D array textures.
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: 1D array textures are not supported");
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}
	if (is1D && This->numLevels > 1)
	{
		// The WebGPU spec: "1d" textures cannot have mipmaps.
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: 1D textures cannot have mip levels in WebGPU");
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}
	WGPUTextureFormat format = ris_ktxGetWGPUTextureFormat(static_cast<VkFormat>(This->vkFormat));
	if (format == WGPUTextureFormat_Undefined)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: vkFormat %u has no WebGPU format", static_cast<uint32_t>(This->vkFormat));
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}

	// Block layout from the DFD (1x1 texel blocks for uncompressed formats).
	const uint32_t* bdb = This->pDfd + 1;
	uint32_t blockWidth = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION0) + 1;
	uint32_t blockHeight = KHR_DFDVAL(bdb, TEXELBLOCKDIMENSION1) + 1;
	uint32_t bytesPerBlock = KHR_DFDVAL(bdb, BYTESPLANE0);
	if (This->baseWidth % blockWidth != 0 || (!is1D && This->baseHeight % blockHeight != 0))
	{
		// WebGPU requires the size of a block-compressed texture to be a multiple of the block size.
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: size %ux%u is not a multiple of the %ux%u block size", This->baseWidth, This->baseHeight, blockWidth, blockHeight);
		return KTX_INVALID_OPERATION;
	}
	if (is1D && (blockWidth != 1 || blockHeight != 1))
	{
		// The WebGPU spec: "1d" textures cannot use compressed formats.
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: 1D textures cannot use block-compressed formats in WebGPU");
		return KTX_UNSUPPORTED_TEXTURE_TYPE;
	}

	if (This->pData == nullptr)
	{
		KTX_error_code result = ktxTexture_LoadImageData(ktxTexture(This), nullptr, 0);
		if (result != KTX_SUCCESS)
		{
			return result;
		}
	}

	const uint32_t baseDepth = std::max(1u, This->baseDepth);
	// Images (layers or cube faces) per level for 2D textures; 3D textures store depth slices instead.
	uint32_t numImages = 1;
	if (isCubeArray) numImages = This->numLayers * 6u;
	else if (isCubemap) numImages = 6u;
	else if (!is1D && !is3D) numImages = This->numLayers;

	WGPUTextureBindingViewDimension bindingViewDimension = WGPU_TEXTURE_BINDING_VIEW_DIMENSION_INIT;
	WGPUTextureDescriptor descriptor = {};
	descriptor.usage = (usage == 0 ? WGPUTextureUsage_TextureBinding : usage) | WGPUTextureUsage_CopyDst;
	descriptor.dimension = is1D ? WGPUTextureDimension_1D : (is3D ? WGPUTextureDimension_3D : WGPUTextureDimension_2D);
	descriptor.size.width = This->baseWidth;
	descriptor.size.height = is1D ? 1u : This->baseHeight;
	descriptor.size.depthOrArrayLayers = is1D ? 1u : (is3D ? baseDepth : numImages);
	descriptor.format = format;
	descriptor.mipLevelCount = This->numLevels;
	descriptor.sampleCount = 1;
	descriptor.label.length = WGPU_STRLEN;
	if (isCubeArray)
	{
		// Without this the texture is a 2D array with numLayers * 6 layers, which cannot be sampled as a cube array.
		bindingViewDimension.textureBindingViewDimension = WGPUTextureViewDimension_CubeArray;
		descriptor.nextInChain = &bindingViewDimension.chain;
	}
	else if (isCubemap)
	{
		// Without this the texture is a 2D array with 6 layers, which cannot be sampled as a cube.
		bindingViewDimension.textureBindingViewDimension = WGPUTextureViewDimension_Cube;
		descriptor.nextInChain = &bindingViewDimension.chain;
	}

	WGPUTexture texture = s_wgpuDeviceCreateTexture(device, &descriptor);
	if (texture == nullptr)
	{
		if (ris_ktxLogging_IsEnabled()) ris_ktxLogError("ris_ktxTexture2_WGPUUpload: wgpuDeviceCreateTexture returned null");
		return KTX_INVALID_OPERATION;
	}

	// 1D: one image per level, written with height 1.
	// 2D and 2D-array: KTX2 stores the images of a level (layers, then faces) one after another, so each level is one write.
	// Cube maps: write each face separately at origin.z = face (+X, -X, +Y, -Y, +Z, -Z).
	// Cube arrays: write each face of each layer separately at origin.z = layer * 6 + face.
	// 3D: write each depth slice of a level separately at origin.z = slice; level has max(1, baseDepth >> level) slices.
	for (uint32_t level = 0; level < This->numLevels; ++level)
	{
		uint32_t blocksWide = (std::max(1u, This->baseWidth >> level) + blockWidth - 1) / blockWidth;
		uint32_t blocksHigh = is1D ? 1u : (std::max(1u, This->baseHeight >> level) + blockHeight - 1) / blockHeight;

		WGPUTexelCopyBufferLayout layout = {};
		layout.offset = 0;
		layout.bytesPerRow = blocksWide * bytesPerBlock;
		layout.rowsPerImage = blocksHigh;

		// Copy the physical (block-aligned) size of the level, as WebGPU requires for compressed formats.
		WGPUExtent3D writeSize = {};
		writeSize.width = blocksWide * blockWidth;
		writeSize.height = is1D ? 1u : blocksHigh * blockHeight;
		writeSize.depthOrArrayLayers = (isCubemap || is3D) ? 1u : numImages;

		uint32_t layerCount = 1;
		uint32_t faceCount = 1;
		if (isCubeArray)
		{
			layerCount = This->numLayers;
			faceCount = 6u;
		}
		else if (isCubemap)
		{
			faceCount = 6u;
		}
		else if (is3D)
		{
			// Depth slices use the faceSlice argument of ktxTexture_GetImageOffset().
			faceCount = std::max(1u, baseDepth >> level);
		}

		for (uint32_t layer = 0; layer < layerCount; ++layer)
		{
			for (uint32_t face = 0; face < faceCount; ++face)
			{
				ktx_size_t offset = 0;
				ktxTexture_GetImageOffset(ktxTexture(This), level, layer, face, &offset);
				size_t writeBytes = static_cast<size_t>(ktxTexture_GetImageSize(ktxTexture(This), level)) * writeSize.depthOrArrayLayers;

				WGPUTexelCopyTextureInfo destination = {};
				destination.texture = texture;
				destination.mipLevel = level;
				destination.origin.z = isCubeArray ? layer * 6u + face : face;
				destination.aspect = WGPUTextureAspect_All;

				s_wgpuQueueWriteTexture(queue, &destination, This->pData + offset, writeBytes, &layout, &writeSize);
			}
		}
	}

	*pTexture = texture;
	return KTX_SUCCESS;
}

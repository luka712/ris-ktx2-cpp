#pragma once

/**
 * @file ris_ktxWGPU.hpp
 * @brief WebGPU upload of KTX2 textures: load the WebGPU functions, map a VkFormat to a WGPUTextureFormat,
 *        and create a WGPUTexture with all levels, layers and faces uploaded.
 *
 * Uses the webgpu.h from webgpu-native/webgpu-headers (vendored in vendor/webgpu/). ris_ktx2 does not link
 * against any WebGPU implementation: the caller passes its implementation's wgpuGetProcAddress to
 * ris_ktxLoadWGPU(), the same way ris_ktxLoadOpenGL() works for OpenGL. The implementation (wgpu-native,
 * Dawn, ...) must be built against the same webgpu.h version, as enum values and structs changed between
 * header versions.
 *
 * @note AI-generated documentation.
 */

#include "ktx.h"
#include "macros.hpp"
#include <stdint.h>
#include <stddef.h>
#include <vulkan/vulkan.h>
#include "webgpu/webgpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Load the WebGPU functions needed by ris_ktxTexture2_WGPUUpload().
 *
 * Call it once before the first upload. Resolves wgpuDeviceCreateTexture and wgpuQueueWriteTexture
 * through @p getProcAddress. From C#, pass the address of the native wgpuGetProcAddress export of your
 * WebGPU library (e.g. NativeLibrary.GetExport(handle, "wgpuGetProcAddress")).
 *
 * @param getProcAddress The WebGPU implementation's wgpuGetProcAddress.
 * @return KTX_SUCCESS on success, KTX_INVALID_VALUE if @p getProcAddress is null,
 *         or KTX_NOT_FOUND if a required function could not be resolved (nothing is loaded then).
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxLoadWGPU(WGPUProcGetProcAddress getProcAddress);

/**
 * @brief Get the WebGPU texture format that matches a Vulkan format.
 *
 * Mapped: R8 and R8G8 (UNORM/SNORM/UINT/SINT), R8G8B8A8, B8G8R8A8 and A8B8G8R8_PACK32 UNORM/SRGB, BC1-BC7, ETC2/EAC and the ASTC LDR (UNORM/SRGB) block formats.
 * BC1 RGB formats map to the BC1 RGBA formats, as WebGPU has no RGB-only BC1 format.
 *
 * @param vkFormat The Vulkan format, e.g. from ris_ktxTexture2_GetVkFormat().
 * @return The matching WGPUTextureFormat, or WGPUTextureFormat_Undefined (0) if the format has no WebGPU equivalent.
 * @note AI-generated documentation.
 */
API_EXPORT
WGPUTextureFormat ris_ktxGetWGPUTextureFormat(VkFormat vkFormat);

/**
 * @brief Create a WebGPU texture from the texture and upload all of its images.
 *
 * The WebGPU equivalent of ris_ktxTexture2_GLUpload(). Requires ris_ktxLoadWGPU() to have been called.
 * Does not transcode: call ris_ktxTexture2_TranscodeBasis() first if ris_ktxTexture2_NeedsTranscoding()
 * returns 1.
 * A 1D texture uses WGPUTextureDimension_1D with height = 1 and depthOrArrayLayers = 1.
 * A 2D texture uses WGPUTextureDimension_2D with depthOrArrayLayers = 1, a 2D array uses the layer count,
 * a cube map uses depthOrArrayLayers = 6 with WGPUTextureBindingViewDimension set to Cube (face order
 * +X, -X, +Y, -Y, +Z, -Z, written at origin.z = face), and a cube array uses depthOrArrayLayers = numLayers * 6
 * with WGPUTextureBindingViewDimension set to CubeArray (written at origin.z = layer * 6 + face).
 * A 3D texture uses WGPUTextureDimension_3D with depthOrArrayLayers = baseDepth; each level has
 * max(1, baseDepth >> level) depth slices, written at origin.z = slice.
 * A 2D texture or 2D array writes each mip level with one wgpuQueueWriteTexture call; cube maps,
 * cube arrays and 3D textures write each face or depth slice separately.
 * WebGPU has no 1D arrays, 1D mipmaps or compressed 1D textures, so such 1D textures are rejected.
 *
 * @param This       Texture to upload. Its image data is loaded first if it is not loaded yet.
 * @param device     WebGPU device that creates the texture.
 * @param queue      Queue of @p device used to write the image data.
 * @param usage      WGPUTextureUsage flags. 0 selects CopyDst | TextureBinding; CopyDst is always added.
 * @param pTexture   Receives the created WGPUTexture. Release it with wgpuTextureRelease().
 * @return KTX_SUCCESS on success,
 *         KTX_INVALID_VALUE if an argument is null,
 *         KTX_INVALID_OPERATION if ris_ktxLoadWGPU() was not called, the texture still needs transcoding,
 *         is supercompressed with Zstd/ZLIB, its size is not a multiple of the block size, or the device returned no texture,
 *         KTX_UNSUPPORTED_TEXTURE_TYPE if the format has no WebGPU equivalent or the texture type is not supported by WebGPU,
 *         or another KTX_error_code if loading the image data fails.
 * @note AI-generated documentation.
 */
API_EXPORT
KTX_error_code ris_ktxTexture2_WGPUUpload(
    ktxTexture2 *This,
    WGPUDevice device,
    WGPUQueue queue,
    WGPUTextureUsage usage,
    WGPUTexture *pTexture);

#ifdef __cplusplus
} // extern "C"
#endif

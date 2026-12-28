#pragma once

#ifndef RIS_KTX2_NO_WGPU

/**
 * @file wgpu.hpp
 * @brief C++ API for uploading Ktx2Texture instances to WebGPU.
 *
 * @note AI-generated documentation.
 */

#include "ktx2_texture.hpp"
#include "ktx_error_code.hpp"
#include "webgpu/webgpu.h"

namespace ris_ktx2 {

/**
 * @brief Load the WebGPU functions needed by ris_ktx2::WgpuUpload().
 *
 * Resolves wgpuDeviceCreateTexture and wgpuQueueWriteTexture through @p get_proc_address.
 *
 * @param get_proc_address The WebGPU implementation's wgpuGetProcAddress function.
 * @return KtxErrorCode::Success on success, KtxErrorCode::InvalidValue if null, or KtxErrorCode::NotFound if a symbol could not be resolved.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode LoadWGPU(WGPUProcGetProcAddress get_proc_address);

/**
 * @brief Map a Vulkan VkFormat to the corresponding WGPUTextureFormat.
 *
 * @param vk_format Vulkan format value.
 * @return Matching WGPUTextureFormat, or WGPUTextureFormat_Undefined if unmapped.
 * @note AI-generated documentation.
 */
API_EXPORT WGPUTextureFormat GetWGPUTextureFormat(VkFormat vk_format);

/**
 * @brief Create a WGPUTexture from a Ktx2Texture and upload all levels, layers, and faces.
 *
 * Requires ris_ktx2::LoadWGPU() to have been called first.
 *
 * @param texture Source texture to upload.
 * @param device Target WebGPU device.
 * @param queue Target WebGPU queue.
 * @param usage Extra WGPUTextureUsage flags (0 defaults to WGPUTextureUsage_TextureBinding; CopyDst is always added).
 * @param out_texture Receives the created WGPUTexture handle.
 * @return KtxErrorCode::Success on success, or a KtxErrorCode on failure.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode WgpuUpload(Ktx2Texture& texture, WGPUDevice device, WGPUQueue queue,
                                   WGPUTextureUsage usage, WGPUTexture* out_texture);

}  // namespace ris_ktx2

#endif  // RIS_KTX2_NO_WGPU

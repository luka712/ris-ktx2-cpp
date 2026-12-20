#pragma once

#ifndef RIS_KTX2_NO_WGPU

/**
 * @file WGPU.hpp
 * @brief C++ API for uploading Ktx2Texture instances to WebGPU.
 *
 * @note AI-generated documentation.
 */

#include "Ktx2Texture.hpp"
#include "webgpu/webgpu.h"
#include "KtxErrorCode.hpp"

namespace ris_ktx2
{

/**
 * @brief Load the WebGPU functions needed by ris_ktx2::wgpuUpload().
 *
 * Resolves wgpuDeviceCreateTexture and wgpuQueueWriteTexture through @p getProcAddress.
 *
 * @param getProcAddress The WebGPU implementation's wgpuGetProcAddress function.
 * @return KtxErrorCode::SUCCESS on success, KtxErrorCode::INVALID_VALUE if null, or KtxErrorCode::NOT_FOUND if a symbol could not be resolved.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode loadWGPU(WGPUProcGetProcAddress getProcAddress);

/**
 * @brief Map a Vulkan VkFormat to the corresponding WGPUTextureFormat.
 *
 * @param vkFormat Vulkan format value.
 * @return Matching WGPUTextureFormat, or WGPUTextureFormat_Undefined if unmapped.
 * @note AI-generated documentation.
 */
API_EXPORT WGPUTextureFormat getWGPUTextureFormat(VkFormat vkFormat);

/**
 * @brief Create a WGPUTexture from a Ktx2Texture and upload all levels, layers, and faces.
 *
 * Requires ris_ktx2::loadWGPU() to have been called first.
 *
 * @param texture Source texture to upload.
 * @param device Target WebGPU device.
 * @param queue Target WebGPU queue.
 * @param usage Extra WGPUTextureUsage flags (0 defaults to WGPUTextureUsage_TextureBinding; CopyDst is always added).
 * @param pTexture Receives the created WGPUTexture handle.
 * @return KtxErrorCode::SUCCESS on success, or a KtxErrorCode on failure.
 * @note AI-generated documentation.
 */
API_EXPORT KtxErrorCode wgpuUpload(
    Ktx2Texture& texture,
    WGPUDevice device,
    WGPUQueue queue,
    WGPUTextureUsage usage,
    WGPUTexture* pTexture);

} // namespace ris_ktx2

#endif // RIS_KTX2_NO_WGPU

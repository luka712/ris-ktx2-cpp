// src/cpp/WGPU.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#define WGPU_SKIP_DECLARATIONS
#include "ris-ktx2/WGPU.hpp"
#include "ris_ktxWGPU.hpp"

namespace ris_ktx2
{

KtxErrorCode loadWGPU(WGPUProcGetProcAddress getProcAddress)
{
	return static_cast<KtxErrorCode>(ris_ktxLoadWGPU(getProcAddress));
}

WGPUTextureFormat getWGPUTextureFormat(VkFormat vkFormat)
{
	return ris_ktxGetWGPUTextureFormat(vkFormat);
}

KtxErrorCode wgpuUpload(Ktx2Texture& texture, WGPUDevice device, WGPUQueue queue, WGPUTextureUsage usage, WGPUTexture* pTexture)
{
	return static_cast<KtxErrorCode>(ris_ktxTexture2_WGPUUpload(texture.m_texture, device, queue, usage, pTexture));
}

} // namespace ris_ktx2

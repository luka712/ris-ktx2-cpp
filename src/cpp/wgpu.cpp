// src/cpp/wgpu.cpp
// Thin C++ layer wrapping ONLY the ris_ktx* C API.

#define WGPU_SKIP_DECLARATIONS
#include "ris-ktx2/wgpu.hpp"

#include "ris_ktxWGPU.hpp"

namespace ris_ktx2 {

KtxErrorCode LoadWGPU(WGPUProcGetProcAddress get_proc_address) {
  return static_cast<KtxErrorCode>(ris_ktxLoadWGPU(get_proc_address));
}

WGPUTextureFormat GetWGPUTextureFormat(VkFormat vk_format) {
  return ris_ktxGetWGPUTextureFormat(vk_format);
}

KtxErrorCode WgpuUpload(Ktx2Texture& texture, WGPUDevice device, WGPUQueue queue,
                        WGPUTextureUsage usage, WGPUTexture* out_texture) {
  return static_cast<KtxErrorCode>(
      ris_ktxTexture2_WGPUUpload(texture.texture_, device, queue, usage, out_texture));
}

}  // namespace ris_ktx2

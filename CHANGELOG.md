# Changelog

## [0.1.0] - Unreleased

### Added
- From ris-ktx2-ts 0.4.0: `ris_ktxTexture2_GetLevelSize`. `ris_ktxGetWGPUTextureFormat` also maps `B8G8R8A8` and `A8B8G8R8_PACK32` UNORM/SRGB (ris-ktx2-ts 0.5.0).
- Load from memory and write to memory: `ris_ktxTexture2_CreateFromMemory`, `ris_ktxTexture2_WriteToMemory`, `ris_ktxTexture2_FreeMemory`.
- `ris_ktxTexture2_DecodeAstc`, `ris_ktxTexture2_GetNumLayers`, `ris_ktxTexture2_IsArray`, `ris_ktxTexture2_GetNumFaces`, `ris_ktxTexture2_IsCubemap`, `ris_ktxTexture2_GetTransferFunction_e`.
- Key-value metadata: `ris_ktxTexture2_AddKVPair`, `ris_ktxTexture2_AddKVPairString`, `ris_ktxTexture2_DeleteKVPair`, `ris_ktxTexture2_FindValue`, `ris_ktxTexture2_GetKVPairCount`, `ris_ktxTexture2_GetKVPair`, `ris_ktxTexture2_GetKVData`, `ris_ktxTexture2_GetKVDataLen`.
- Texture property getters: `ris_ktxTexture2_GetDepth`, `ris_ktxTexture2_GetNumDimensions`, `ris_ktxTexture2_IsCompressed`, `ris_ktxTexture2_GetGenerateMipmaps`, `ris_ktxTexture2_GetOrientation`.
- DFD accessors: `ris_ktxTexture2_GetPrimaries_e`, `ris_ktxTexture2_GetPremultipliedAlpha`, `ris_ktxTexture2_GetNumComponents`, `ris_ktxTexture2_GetComponentInfo`, `ris_ktxTexture2_GetDfd`, `ris_ktxTexture2_GetDfdSize`.
- `ris_ktxGetFormatInfo` (block layout of a `VkFormat`), `ris_ktxErrorString`.
- OpenGL upload: `ris_ktxLoadOpenGL`, `ris_ktxTexture2_GLUpload`.
- Vulkan upload (`ris_ktxVulkan.hpp`), wrapping libktx's Vulkan loader: `ris_ktxVulkanDeviceInfo_Create[Ex]`, `ris_ktxVulkanDeviceInfo_Construct[Ex]`, `ris_ktxVulkanDeviceInfo_Destruct`, `ris_ktxVulkanDeviceInfo_Destroy`, `ris_ktxTexture2_VkUpload[Ex]`, `ris_ktxVulkanTexture_Destruct`. The Ex variants resolve Vulkan through the caller's `vkGetInstanceProcAddr`, so the Vulkan loader is not linked. libktx is now built with its `vulkan` feature.
- Examples in `examples/` (SDL3 + OpenGL, SDL3 + Dawn WebGPU, SDL3 + Vulkan), off by default (`RIS_KTX2_BUILD_EXAMPLES`, `RIS_KTX2_BUILD_WEBGPU_EXAMPLE`, `RIS_KTX2_BUILD_VULKAN_EXAMPLE`).
- WebGPU upload (`ris_ktxWGPU.hpp`): `ris_ktxLoadWGPU`, `ris_ktxTexture2_WGPUUpload`, `ris_ktxGetWGPUTextureFormat`. The WebGPU functions are resolved at runtime, so no WebGPU implementation is linked. Vendors `webgpu.h` from webgpu-native/webgpu-headers in `vendor/webgpu/` (BSD-3-Clause). `ris_ktxTexture2_WGPUUpload` also creates cube maps (`depthOrArrayLayers` = 6, binding view dimension Cube, one write per face); cube arrays are not supported.
- `ris_ktxAstcParams` gained `mode`, `normalMap` and `threadCount`.
- Release archives ship the license texts of all bundled third-party code (`third_party/`).
- Standalone repository for the native library (split out of `RisKtx2`).
- Installable CMake package (`ris_ktx2::ris_ktx2`) and install rules (headers go to `include/ris_ktx2/`).
- GitHub Actions: CI plus release publishing with prebuilt binaries for Linux, Windows and macOS.
- Static library support (`BUILD_SHARED_LIBS=OFF`).

### Changed
- `vendor/` is a public build-tree include directory (for `webgpu/webgpu.h`); `webgpu.h` and its license are installed to `include/ris_ktx2/webgpu/`.
- Public headers compile as C (C11; C99 apart from one pedantic warning inside `ktx.h`).
- `ris_ktxTexture2_CreateFromNamedFile` takes `ktxTextureCreateFlags` (a `uint32_t`, as in libktx) instead of `ktxTextureCreateFlagBits`. The ABI is unchanged.
- `ris_ktxTexture2_CompressAstcEx` uses the `mode` from the params instead of always LDR. A zeroed `mode` (`DEFAULT`) still selects LDR for 8-bit textures.
- Headers are installed to `include/ris_ktx2/`.
- Depends on `vulkan-headers` instead of the full Vulkan loader.
- Tests are optional (`RIS_KTX2_BUILD_TESTS`) and no longer built when consumed as a dependency.
- `CMAKE_OSX_ARCHITECTURES` is no longer hard-coded; the macOS scripts pass it.

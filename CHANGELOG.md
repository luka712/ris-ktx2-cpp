# Changelog

## [0.1.0] - Unreleased

### Added
- Load from memory and write to memory: `ris_ktxTexture2_CreateFromMemory`, `ris_ktxTexture2_WriteToMemory`, `ris_ktxTexture2_FreeMemory`.
- `ris_ktxTexture2_DecodeAstc`, `ris_ktxTexture2_GetNumLayers`, `ris_ktxTexture2_IsArray`, `ris_ktxTexture2_GetTransferFunction_e`.
- `ris_ktxGetFormatInfo` (block layout of a `VkFormat`), `ris_ktxErrorString`.
- OpenGL upload: `ris_ktxLoadOpenGL`, `ris_ktxTexture2_GLUpload`.
- `ris_ktxAstcParams` gained `mode`, `normalMap` and `threadCount`.
- Release archives ship the license texts of all bundled third-party code (`third_party/`).
- Standalone repository for the native library (split out of `RisKtx2`).
- Installable CMake package (`ris_ktx2::ris_ktx2`) and install rules (headers go to `include/ris_ktx2/`).
- GitHub Actions: CI plus release publishing with prebuilt binaries for Linux, Windows and macOS.
- Static library support (`BUILD_SHARED_LIBS=OFF`).

### Changed
- Public headers compile as C (C11; C99 apart from one pedantic warning inside `ktx.h`).
- `ris_ktxTexture2_CreateFromNamedFile` takes `ktxTextureCreateFlags` (a `uint32_t`, as in libktx) instead of `ktxTextureCreateFlagBits`. The ABI is unchanged.
- `ris_ktxTexture2_CompressAstcEx` uses the `mode` from the params instead of always LDR. A zeroed `mode` (`DEFAULT`) still selects LDR for 8-bit textures.
- Headers are installed to `include/ris_ktx2/`.
- Depends on `vulkan-headers` instead of the full Vulkan loader.
- Tests are optional (`RIS_KTX2_BUILD_TESTS`) and no longer built when consumed as a dependency.
- `CMAKE_OSX_ARCHITECTURES` is no longer hard-coded; the macOS scripts pass it.

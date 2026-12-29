# ris-ktx2-cpp

A thin wrapper around [Khronos KTX-Software](https://github.com/KhronosGroup/KTX-Software) (libktx) for creating, reading, writing, compressing (Basis Universal, ASTC), and transcoding KTX2 texture files.

It has three layers:

- **C API** (`include/ris_ktx*.hpp`, `ris_ktx*` functions): a stable, P/Invoke-friendly C ABI, designed to be consumed from C# via P/Invoke, but usable from any language that supports C interop.
- **C++ API** (`include/ris-ktx2/`, `namespace ris_ktx2`): a thin Google C++ Style layer over the C API with the RAII class `ris_ktx2::Ktx2Texture`.
- **WebAssembly** (`wasm/`): the C++ API compiled with Emscripten and Embind as ES modules, single-threaded (`ris_ktx2`) and multi-threaded (`ris_ktx2_mt`), with TypeScript declarations.

## What this project does

- **Load KTX2 files** from disk into memory (`ris_ktxTexture2_CreateFromNamedFile`)
- **Create KTX2 textures** from raw image data (`ris_ktxTexture2_Create`)
- **Write KTX2 files** back to disk (`ris_ktxTexture2_WriteToNamedFile`)
- **Compress textures** with Basis Universal (ETC1S or UASTC) (`ris_ktxTexture2_CompressBasisEx`)
- **Transcode** Basis Universal compressed textures to GPU-ready formats like BC7, ETC2, ASTC, etc. (`ris_ktxTexture2_TranscodeBasis`)
- **Load from / write to memory** (`ris_ktxTexture2_CreateFromMemory`, `ris_ktxTexture2_WriteToMemory`)
- **Compress to ASTC and decode ASTC** (`ris_ktxTexture2_CompressAstcEx`, `ris_ktxTexture2_DecodeAstc`)
- **Convert RGBA8 textures to compact 16-bit formats** (`ris_ktxTexture2_ConvertCompact`: `R4G4B4A4`, `R5G6B5`, `R5G5B5A1`)
- **Supercompress** with Zstandard or ZLIB (`ris_ktxTexture2_DeflateZstd`, `ris_ktxTexture2_DeflateZLIB`)
- **Upload to OpenGL** (`ris_ktxTexture2_GLUpload`)
- **Upload to WebGPU** (`ris_ktxTexture2_WGPUUpload`, header `ris_ktxWGPU.hpp`), without linking a WebGPU implementation: pass its `wgpuGetProcAddress` to `ris_ktxLoadWGPU`
- **Upload to Vulkan** (`ris_ktxTexture2_VkUpload[Ex]`, `ris_ktxVulkanDeviceInfo_*`, `ris_ktxVulkanTexture_Destruct`, header `ris_ktxVulkan.hpp`), libktx's Vulkan loader without linking the Vulkan loader: pass your `vkGetInstanceProcAddr` in `ktxVulkanFunctions` to `ris_ktxVulkanDeviceInfo_CreateEx`
- **Query texture properties** (width, height, depth, dimensions, format, mip levels, layers, faces, cube maps, compression, generateMipmaps, orientation, data size, offsets, DFD, etc.)
- **Read and write key-value metadata** (`ris_ktxTexture2_AddKVPair`, `ris_ktxTexture2_AddKVPairString`, `ris_ktxTexture2_FindValue`, `ris_ktxTexture2_DeleteKVPair`, `ris_ktxTexture2_GetKVPair`)
- **Load PNG images** via STB Image (`ris_stbi_load`) for use as source data
- **Load from and write to streams** (`ris_ktxTexture2_CreateFromStdioStream`, `ris_ktxTexture2_CreateFromStream`, `ris_ktxTexture2_WriteToStdioStream`, `ris_ktxTexture2_WriteToStream`) and **set images** from memory or stdio (`ris_ktxTexture2_SetImageFromMemory`, `ris_ktxTexture2_SetImageFromStdioStream`)
- **Deferred loading**: load without image data and load it later (`ris_ktxTexture2_LoadImageData`, `ris_ktxTexture2_LoadDeflatedImageData`)
- **Iterate levels and faces** (`ris_ktxTexture2_IterateLevels`, `ris_ktxTexture2_IterateLevelFaces`, `ris_ktxTexture2_IterateLoadLevelFaces`)
- **Set DFD fields** (`ris_ktxTexture2_SetTransferFunction`, `ris_ktxTexture2_SetPrimaries`, `ris_ktxTexture2_SetOETF`)
- **Video texture info** (`ris_ktxTexture2_IsVideo`, `ris_ktxTexture2_GetDuration`, `ris_ktxTexture2_GetTimescale`, `ris_ktxTexture2_GetLoopcount`)
- **Name strings** for supercompression schemes and transcode formats (`ris_ktxSupercompressionSchemeString`, `ris_ktxTranscodeFormatString`)

## Why this wrapper exists

The Khronos KTX library is a C++ library with a C API (`ktx.h`), but:
- Some structs and enums are not ideal for direct P/Invoke (e.g., C++ `bool` size mismatches)
- We wanted a curated, stable subset of functionality with consistent naming
- We wanted built-in logging via spdlog for debugging texture pipeline issues

This wrapper solves those issues by:
- Using plain C structs with `extern "C"` linkage
- Replacing C++ `bool` with `uint32_t` (0/1) for blittable P/Invoke compatibility
- Exposing only the functions needed for texture pipeline operations
- Adding null-check guards and debug logging

## Prerequisites

- [CMake](https://cmake.org/) 3.30+
- [vcpkg](https://vcpkg.io/) for dependency management
- C++20 compiler
- Platform-specific toolchain (see per-platform sections below)

### Dependencies (managed via vcpkg)

| Package   | Purpose                                    |
|-----------|-------------------------------------------|
| `ktx`     | Khronos KTX-Software library               |
| `spdlog`  | Logging                                    |
| `vulkan`  | Vulkan headers (for `VkFormat`)            |
| `catch2`  | Testing framework (tests only)             |

Install them via `vcpkg install` or let the build scripts handle it.

## Download

Prebuilt shared libraries for Linux (x64, ARM64), Windows (x64, ARM64), macOS (Apple Silicon), iOS/iPadOS and Android are attached to every
[GitHub release](https://github.com/luka712/ris-ktx2-cpp/releases). See [RELEASING.md](./RELEASING.md) for the contents and layout of each archive.

The Windows DLL requires the Microsoft Visual C++ Redistributable for Visual Studio 2015-2022 (x64 or ARM64):
https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist

## Build

In CLion (or any IDE with CMake preset support), copy `CMakeUserPresets.template.json` to `CMakeUserPresets.json` (git-ignored) and replace `/path/to/vcpkg` with your vcpkg checkout. Then pick a preset:

| Preset | Build dir |
| --- | --- |
| Debug (local vcpkg) | `cmake-build-debug` |
| Release (local vcpkg) | `cmake-build-release` |
| Debug ARM64 (local vcpkg) | `cmake-build-debug-arm64` |
| Release ARM64 (local vcpkg) | `cmake-build-release-arm64` |

ARM64 presets cross-compile with `aarch64-linux-gnu-g++` and the `arm64-linux` vcpkg triplet (`sudo apt install g++-aarch64-linux-gnu`).

From a terminal, without the user presets: `VCPKG_ROOT=/path/to/vcpkg cmake --preset debug && cmake --build --preset debug` (also `release`, `debug-arm64`, `release-arm64`).

Or use the platform scripts below.

All build scripts are in `scripts/`. Templates are provided for you to copy and customize with your local vcpkg path.

### Linux (x64)

1. Copy `scripts/build_linux.template.sh` to `scripts/build_linux.sh` and set your vcpkg path.
2. Build:
   ```bash
   ./scripts/build_linux.sh debug    # or release
   ```
3. Output:
   - Shared library: `cmake-build-debug/libris_ktx2.so`
   - Tests: `cmake-build-debug/ris_ktx2_tests`

### Linux (ARM64)

Requires ARM64 cross-compiler:
```bash
sudo apt install g++-aarch64-linux-gnu
```

1. Copy `scripts/build_linux_arm.template.sh` to `scripts/build_linux_arm.sh` and set your vcpkg path.
2. Build:
   ```bash
   ./scripts/build_linux_arm.sh debug    # or release
   ```
3. Output:
   - Shared library: `cmake-build-debug-arm64/libris_ktx2.so`

You will need vcpkg packages compiled for `arm64-linux` triplet. To install them:
```bash
vcpkg install --triplet arm64-linux
```

### Windows (x64)

Requires Visual Studio 2022 with C++ workload.

1. Copy `scripts/build_windows.template.ps1` to `scripts/build_windows.ps1` and set your vcpkg path.
2. Build:
   ```powershell
   .\scripts\build_windows.ps1 Debug    # or Release
   ```
3. Output:
   - Shared library: `cmake-build-debug-win64/Debug/ris_ktx2.dll`
   - Tests: `cmake-build-debug-win64/Debug/ris_ktx2_tests.exe`

### Windows (ARM64)

1. Copy `scripts/build_windows_arm.template.ps1` to `scripts/build_windows_arm.ps1` and set your vcpkg path.
2. Build:
   ```powershell
   .\scripts\build_windows_arm.ps1 Release    # or Debug
   ```
3. Output:
   - Shared library: `cmake-build-release-arm64/Release/ris_ktx2.dll`

You will need vcpkg packages compiled for `arm64-windows` triplet:
```powershell
vcpkg install --triplet arm64-windows
```

### macOS (Apple Silicon)

1. Copy `scripts/build_macos.template.sh` to `scripts/build_macos.sh` and set your vcpkg path.
2. Build:
   ```bash
   ./scripts/build_macos.sh
   ```
3. Output:
   - Shared library: `cmake-build-debug-macos-xcode/Debug/libris_ktx2.dylib`

## Running Tests

After building, run the test executable:

```bash
# Linux / macOS
./cmake-build-debug/ris_ktx2_tests

# Windows
.\cmake-build-debug-win64\Debug\ris_ktx2_tests.exe
```

Tests cover:
- Loading KTX2 files
- Transcoding to BC7 and ETC2
- Writing textures with Basis Universal compression
- Creating textures with manual mip levels

## Examples

Four small programs in `examples/` load a `.ktx2` file (default: `test_files/test_basis_uastc.ktx2`). The SDL3 graphics examples transcode it to RGBA8 if needed and draw it on a fullscreen quad. The ImGui example lists the texture properties. They are off by default, so the library build does not need SDL3, Dawn, volk or Dear ImGui.

| Example | CMake option | vcpkg feature | Uses |
|---------|--------------|---------------|------|
| `examples/sdl3_opengl` | `RIS_KTX2_BUILD_EXAMPLES` | `examples` (SDL3, glad) | OpenGL 3.3 core, `ris_ktxLoadOpenGL` + `ris_ktxTexture2_GLUpload` |
| `examples/sdl3_webgpu` | `RIS_KTX2_BUILD_WEBGPU_EXAMPLE` | `webgpu-example` (SDL3, Dawn) | Dawn, `ris_ktxLoadWGPU(wgpuGetProcAddress)` + `ris_ktxTexture2_WGPUUpload` |
| `examples/sdl3_vulkan` | `RIS_KTX2_BUILD_VULKAN_EXAMPLE` | `vulkan-example` (SDL3 with Vulkan, volk) | Vulkan 1.0, `ris_ktxVulkanDeviceInfo_CreateEx(..., vkGetInstanceProcAddr)` + `ris_ktxTexture2_VkUpload` |
| `examples/imgui_properties` | `RIS_KTX2_BUILD_IMGUI_EXAMPLE` | `imgui-example` (SDL3, glad, Dear ImGui) | Dear ImGui inspector for dimensions, format, DFD, mip sizes, key/value metadata, and a 2D preview |

The options select the vcpkg features themselves. Dawn is built from source by vcpkg, which takes a while the first time.

```bash
VCPKG_ROOT=/path/to/vcpkg cmake --preset debug -B cmake-build-examples \
    -DRIS_KTX2_BUILD_EXAMPLES=ON -DRIS_KTX2_BUILD_WEBGPU_EXAMPLE=ON -DRIS_KTX2_BUILD_VULKAN_EXAMPLE=ON \
    -DRIS_KTX2_BUILD_IMGUI_EXAMPLE=ON
cmake --build cmake-build-examples

./cmake-build-examples/examples/sdl3_opengl/sdl3_opengl [file.ktx2]
./cmake-build-examples/examples/sdl3_webgpu/sdl3_webgpu [file.ktx2]
./cmake-build-examples/examples/sdl3_vulkan/sdl3_vulkan [file.ktx2]
./cmake-build-examples/examples/imgui_properties/imgui_properties [file.ktx2]
```

`imgui_properties` shows width, height, depth, levels, layers, faces, vkFormat, compression, supercompression, DFD color fields, per-level sizes and offsets, and key/value metadata. Drop another `.ktx2` file onto the window, or use File > Open.

The WebGPU example includes Dawn's `<dawn/webgpu.h>` before `ris_ktxWGPU.hpp`, so it compiles against Dawn's header instead of the vendored one. It needs Dawn 20261111.144539 or newer (older vcpkg Dawn ports build without the SPIR-V writer, so Vulkan pipelines fail), which the vcpkg baseline in `vcpkg-configuration.json` provides.

The Vulkan example loads Vulkan through SDL (`SDL_Vulkan_GetVkGetInstanceProcAddr`) and volk, so nothing links the Vulkan loader. Its shaders are precompiled SPIR-V in `examples/sdl3_vulkan/shaders.hpp` (GLSL source and the `glslang` command are in the file). It enables `VK_LAYER_KHRONOS_validation` when the layer is installed.

## C++ API (namespace ris_ktx2)

Since 0.2.0 the library has two layers:

- **C API** (`include/ris_ktx*.hpp`, `ris_ktx*` functions): wraps libktx directly and works with libktx's `ktxTexture2*`, the same as in 0.1.0 (no ABI change).
- **C++ API** (`include/ris-ktx2/`, `namespace ris_ktx2`): a thin layer following the Google C++ Style Guide that only calls the `ris_ktx*` C API. `ris_ktx2::Ktx2Texture` is a move-only RAII class that owns a `ktxTexture2*` and frees it with `ris_ktxTexture2_Destroy` in its destructor. Fallible methods return `ris_ktx2::KtxErrorCode`, an enum class matching libktx's `KTX_error_code` (no exceptions).

| Header | Contents |
|---|---|
| `ris-ktx2/astc_block_dimension.hpp` | `ris_ktx2::AstcBlockDimension` (matches `ktx_pack_astc_block_dimension_e`: `D4x4`..`D12x12`, `D3x3x3`..`D6x6x6`, `Max`) |
| `ris-ktx2/astc_encoder_mode.hpp` | `ris_ktx2::AstcEncoderMode` (matches `ktx_pack_astc_encoder_mode_e`: `Default`, `Ldr`, `Hdr`, `Max`) |
| `ris-ktx2/astc_params.hpp` | `ris_ktx2::AstcParams` (C++ ASTC params, defaults set by constructor) |
| `ris-ktx2/astc_quality_level.hpp` | `ris_ktx2::AstcQualityLevel` (matches `ktx_pack_astc_quality_levels_e`: `Fastest`, `Fast`, `Medium`, `Thorough`, `Exhaustive`, `Max`) |
| `ris-ktx2/basis_params.hpp` | `ris_ktx2::BasisParams` (C++ Basis Universal params, defaults set by constructor) |
| `ris-ktx2/color_model.hpp` | `ris_ktx2::ColorModel` (matches `khr_df_model_e`, e.g. `RgbSda`, `Etc1s`, `Uastc`) |
| `ris-ktx2/ktx2_texture.hpp` | `ris_ktx2::Ktx2Texture`, `ris_ktx2::LoadOpenGL`, `ris_ktx2::ErrorString` |
| `ris-ktx2/ktx_error_code.hpp` | `ris_ktx2::KtxErrorCode` (`Success`, `FileDataError`, ..., matches `KTX_error_code`) |
| `ris-ktx2/logging.hpp` | `ris_ktx2::EnableLogging`, `ris_ktx2::IsLoggingEnabled`, `ris_ktx2::MaybeInitLoggingFromEnv` |
| `ris-ktx2/primaries.hpp` | `ris_ktx2::Primaries` (matches `khr_df_primaries_e`, e.g. `Bt709`, `Srgb`, `DisplayP3`) |
| `ris-ktx2/ris_ktx2.hpp` | Umbrella header: `ktx2_texture.hpp`, `logging.hpp` and all parameter/enum headers below (not Vulkan/WGPU) |
| `ris-ktx2/supercompression_scheme.hpp` | `ris_ktx2::SupercompressionScheme` (`None`, `BasisLz`, `Zstd`, `Zlib`; matches `ktxSupercmpScheme`) |
| `ris-ktx2/texture_create_flags.hpp` | `ris_ktx2::TextureCreateFlags` (`NoFlags`, `LoadImageData`, `RawKvData`, `SkipKvData`, `CheckGltfBasisu`; combine with bitwise OR) |
| `ris-ktx2/texture_create_info.hpp` | `ris_ktx2::TextureCreateInfo` (C++ create info, defaults set by constructor) |
| `ris-ktx2/texture_create_storage.hpp` | `ris_ktx2::TextureCreateStorage` (`NoStorage`, `AllocStorage`) |
| `ris-ktx2/transcode_flags.hpp` | `ris_ktx2::TranscodeFlags` (`None`, `PvrtcDecodeToNextPow2`, `TranscodeAlphaDataToOpaqueFormats`, `HighQuality`; combine with bitwise OR) |
| `ris-ktx2/transcode_format.hpp` | `ris_ktx2::TranscodeFormat` (matches `ktx_transcode_fmt_e`, e.g. `RGBA32`, `BC7_RGBA`, `ASTC_4x4_RGBA`) |
| `ris-ktx2/transfer_function.hpp` | `ris_ktx2::TransferFunction` (matches `khr_df_transfer_e`, e.g. `Linear`, `Srgb`) |
| `ris-ktx2/uastc_flags.hpp` | `ris_ktx2::UastcFlags` (`LevelFastest`..`LevelVerySlow`, `FavorUastcError`, `FavorBc7Error`, ETC1 hints; matches `ktx_pack_uastc_flag_bits_e`) |
| `ris-ktx2/vulkan.hpp` | `ris_ktx2::CreateVulkanDeviceInfo[Ex]`, `ris_ktx2::ConstructVulkanDeviceInfo[Ex]`, `ris_ktx2::DestructVulkanDeviceInfo`, `ris_ktx2::DestroyVulkanDeviceInfo`, `ris_ktx2::VkUpload[Ex]`, `ris_ktx2::DestructVulkanTexture` |
| `ris-ktx2/wgpu.hpp` | `ris_ktx2::LoadWGPU`, `ris_ktx2::GetWGPUTextureFormat`, `ris_ktx2::WgpuUpload` |

The C++ API creates textures from `ris_ktx2::TextureCreateInfo`, whose constructor sets the same defaults as `ris_ktxTextureCreateInfo_InitDefaults()` (`vk_format = VK_FORMAT_UNDEFINED`, `base_width`/`base_height = 0`, `base_depth = 1`, `num_dimensions = 2`, `num_levels`/`num_layers`/`num_faces = 1`, `is_array`/`generate_mipmaps = false`); it is converted to `ris_ktxTextureCreateInfo` internally. `ris_ktx2::AstcParams` does the same for `ris_ktxAstcParams` (`quality_level = AstcQualityLevel::Fastest`, `verbose = false`, `block_dimension = AstcBlockDimension::D4x4`, `input_swizzle = "RGBA"`, `mode = AstcEncoderMode::Default`, `normal_map = false`, `thread_count = 0`, `perceptual = false`). `TranscodeBasis` takes `ris_ktx2::TranscodeFormat` and `ris_ktx2::TranscodeFlags` (default `TranscodeFlags::None`). `ris_ktx2::BasisParams` (with `ris_ktx2::UastcFlags`) mirrors `ris_ktxBasisParams` with zero-initialized defaults matching `ris_ktxBasisParams_InitDefaults()`.

```cpp
#include <ris-ktx2/ris_ktx2.hpp>

ris_ktx2::Ktx2Texture texture("texture.ktx2", ris_ktx2::TextureCreateFlags::LoadImageData);
ris_ktx2::KtxErrorCode result = texture.GetLastError();
if (result == ris_ktx2::KtxErrorCode::Success && texture.NeedsTranscoding()) {
  result = texture.TranscodeBasis(ris_ktx2::TranscodeFormat::RGBA32);
}
if (result != ris_ktx2::KtxErrorCode::Success) {
  std::printf("Failed: %s\n", ris_ktx2::ErrorString(result));
}
// texture is destroyed automatically when it goes out of scope.
```

Like the C# `Ktx2Texture`, textures are created with constructors: `Ktx2Texture(const char* file_path, create_flags)`, `Ktx2Texture(const TextureCreateInfo&, TextureCreateStorage storage_allocation = TextureCreateStorage::AllocStorage)` and `Ktx2Texture(const uint8_t* bytes, size_t size, create_flags)`. Constructors do not throw: on failure `IsValid()` is `false` and `GetLastError()` returns the `KtxErrorCode`. The `ktxTexture2*` is private; `ris_ktx2::WgpuUpload` and `ris_ktx2::VkUpload[Ex]` access it as friends.

```cpp
ris_ktx2::Ktx2Texture texture("texture.ktx2");
if (!texture.IsValid()) {
  std::printf("Failed: %s\n", ris_ktx2::ErrorString(texture.GetLastError()));
}

ris_ktx2::TextureCreateInfo info;  // defaults set by the constructor
info.vk_format = VK_FORMAT_R8G8B8A8_UNORM;
info.base_width = 256;
info.base_height = 256;
ris_ktx2::Ktx2Texture created(info, ris_ktx2::TextureCreateStorage::AllocStorage);
```

`Ktx2Texture` mirrors the C API. Besides the constructors above it can also load from an open stdio stream (`Ktx2Texture(FILE*, create_flags)`) or a libktx stream (`Ktx2Texture(ktxStream*, create_flags)`).

| Group | Methods |
|---|---|
| Lifetime and state | `IsValid`, `operator bool`, `GetLastError`, `Reset`, `CreateCopy` |
| Writing | `WriteToNamedFile`, `WriteToMemory` (+ `FreeMemory`), `WriteToStdioStream`, `WriteToStream` |
| Image data | `SetImageFromMemory`, `SetImageFromStdioStream`, `LoadImageData`, `LoadDeflatedImageData`, `GetData`, `GetPData` |
| Compression | `CompressBasis[Ex]`, `CompressAstc[Ex]`, `TranscodeBasis`, `DecodeAstc`, `ConvertCompact`, `DeflateZlib`, `DeflateZstd` |
| Properties | `GetWidth`, `GetHeight`, `GetDepth`, `GetNumDimensions`, `GetNumLevels`, `GetNumLayers`, `GetNumFaces`, `IsArray`, `IsCubemap`, `IsCompressed`, `GetGenerateMipmaps`, `NeedsTranscoding`, `GetVkFormat`, `GetSupercompressionScheme`, `GetDataSize`, `GetDataSizeUncompressed`, `GetImageSize`, `GetLevelSize`, `GetImageOffset`, `GetRowPitch`, `GetElementSize`, `GetOrientation`, `GetPremultipliedAlpha`, `GetNumComponents`, `GetComponentInfo` |
| Video | `IsVideo`, `GetDuration`, `GetTimescale`, `GetLoopcount` |
| DFD | `GetDfd`, `GetDfdSize`, `GetColorModel`, `GetTransferFunction`, `GetPrimaries`, `SetTransferFunction`, `SetPrimaries` |
| Iteration | `IterateLevels`, `IterateLevelFaces`, `IterateLoadLevelFaces` (take a `std::function` callback; returning anything other than `KtxErrorCode::Success` stops iteration) |
| Key/value metadata | `AddKVPair`, `AddKVPairString`, `DeleteKVPair`, `FindValue`, `GetKVPairCount`, `GetKVPair`, `GetKVData`, `GetKVDataLen` |
| Upload | `GlUpload`, `ris_ktx2::WgpuUpload`, `ris_ktx2::VkUpload[Ex]` |
| Free functions | `LoadOpenGL`, `ErrorString`, `SupercompressionSchemeString`, `TranscodeFormatString` |

`TextureCreateInfo::p_dfd` passes a custom DFD when creating a texture (`nullptr` by default, like `ris_ktxTextureCreateInfo::pDfd`). `BasisParams::no_sse` forbids SSE in the Basis encoder (`ris_ktxBasisParams::noSSE`).

## WebAssembly (Emscripten / Embind)

The C++ API can be compiled to WebAssembly as ES modules using Emscripten and Embind for browser, Web Worker, and Node.js JavaScript/TypeScript consumers. There are two builds with the same API:

| Build | Files | Notes |
|---|---|---|
| Single-threaded | `ris_ktx2.mjs`, `ris_ktx2.wasm`, `ris_ktx2.d.ts`, `ris_ktx2.d.mts` | Works everywhere. |
| Multi-threaded (`-pthread`) | `ris_ktx2_mt.mjs`, `ris_ktx2_mt.wasm`, `ris_ktx2_mt.d.ts`, `ris_ktx2_mt.d.mts` | Uses `SharedArrayBuffer`, so the page must be cross-origin isolated (response headers `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`). Faster Basis/ASTC compression. |

Both builds ship TypeScript declarations (`wasm/ris_ktx2.d.ts`). The `.d.mts` copies are what TypeScript looks up for imports of the `.mjs` files.

- Vulkan is omitted (`RIS_KTX2_NO_VULKAN`). WebGL upload is available as `Ktx2Texture.glUpload()`: the Emscripten presets enable the `gl` vcpkg feature so `libktx.a` includes `ktxTexture_GLUpload`.
- WebGPU upload is available as `Ktx2Texture.wgpuUpload()` through Emscripten's built-in emdawnwebgpu port (`--use-port=emdawnwebgpu`, Emscripten 4.0.10 or newer), which implements `webgpu.h` on the browser WebGPU API. The existing WebGPU sources (`src/ris_ktxWGPU.cpp`, `src/cpp/wgpu.cpp`) and headers are reused unchanged apart from calling the directly linked `wgpu*` functions on Emscripten.
- Built with `-sMODULARIZE=1`, `-sEXPORT_ES6=1`, `-sEXPORT_NAME=createRisKtx2Module`, `-sALLOW_MEMORY_GROWTH=1`, `-sENVIRONMENT=web,worker`, and `-sDYNAMIC_EXECUTION=0` (CSP-friendly, no `eval` / `new Function`).
- Uses a project-local vcpkg overlay (`vcpkg-overlays/ktx`) on `wasm32-emscripten` to build static `libktx.a` without KTX-Software's legacy JS targets.
- Logging under `__EMSCRIPTEN__` writes to stdout/console instead of `ris_ktx2.log`.

### Build WASM

```bash
source /path/to/emsdk/emsdk_env.sh
export VCPKG_ROOT=/path/to/vcpkg
export EMSDK=/path/to/emsdk

cmake --preset wasm-release
cmake --build --preset wasm-release
```

Outputs land in `cmake-build-wasm-release/`: `ris_ktx2.mjs`, `ris_ktx2.wasm`, `ris_ktx2.d.ts`, `ris_ktx2.d.mts`, and `libris_ktx2.a`. For the multi-threaded variant, use the `wasm-mt-release` preset (`-DRIS_KTX2_WASM_PTHREADS=ON` with `vcpkg-triplets/wasm32-emscripten-mt.cmake`); its outputs `ris_ktx2_mt.{mjs,wasm,d.ts,d.mts}` land in `cmake-build-wasm-mt-release/`.

Run the Node.js smoke test:

```bash
node wasm/smoke_test.mjs cmake-build-wasm-release/ris_ktx2.mjs
```

### JavaScript / TypeScript Usage

The bindings use TypeScript naming: `PascalCase` types, classes and enum values, `camelCase` methods and properties. Enum values are Embind enum objects; pass `.value` where a bitmask is expected (for example `transcodeFlags`).

```js
import createRisKtx2Module from "./ris_ktx2.mjs";

const mod = await createRisKtx2Module();
const tex = mod.Ktx2Texture.createFromMemory(ktx2Bytes); // Uint8Array
if (tex.isValid() && tex.needsTranscoding()) {
    tex.transcodeBasis(mod.TranscodeFormat.BC7_RGBA, mod.TranscodeFlags.HighQuality.value);
}
const data = tex.getData(); // Uint8Array
tex.delete();
```

#### WebGL upload (`glUpload`)

Pass your WebGL 1 or WebGL 2 context when creating the module. `glUpload()` registers that context with Emscripten's GL layer on first use and makes it current, so no `GL.createContext` / `GL.makeContextCurrent` call is needed.

```js
import createRisKtx2Module from "./ris_ktx2.mjs";

const gl = canvas.getContext("webgl2");
const mod = await createRisKtx2Module({ preinitializedWebGLContext: gl });

const tex = mod.Ktx2Texture.createFromMemory(ktx2Bytes);
if (tex.needsTranscoding()) {
    tex.transcodeBasis(mod.TranscodeFormat.RGBA32, mod.TranscodeFlags.None.value);
}

// result: { error, object, target, ktxError }
//   error    WebGL error code, 0 (gl.NO_ERROR) on success; non-zero on failure
//   object   the created WebGLTexture, or null on failure
//   target   e.g. gl.TEXTURE_2D, gl.TEXTURE_2D_ARRAY, gl.TEXTURE_CUBE_MAP
//   ktxError KtxErrorCode returned by libktx (KtxErrorCode.Success on success)
const result = tex.glUpload();
if (result.error !== 0) throw new Error("glUpload failed: " + result.error);
gl.bindTexture(result.target, result.object);
tex.delete();
```

Enable the WebGL extension for compressed formats before uploading (for example `WEBGL_compressed_texture_astc`). Without a `preinitializedWebGLContext` (and with no current Emscripten GL context), `glUpload()` returns `{ error: 1282, object: null, target: 0, ktxError: KtxErrorCode.InvalidOperation }`. The module also exports Emscripten's GL runtime object as `mod.GL` (`mod.GL.textures` maps GL texture names to `WebGLTexture` objects). To upload to more than one WebGL context, register the other contexts with `mod.GL.registerContext(gl, { majorVersion: 2 })` and make one current with `mod.GL.makeContextCurrent(handle)` before calling `glUpload()`. The same API is available in the multi-threaded `ris_ktx2_mt.mjs` build.

#### WebGPU upload (`wgpuUpload`)

`wgpuUpload()` creates a `GPUTexture` on a browser `GPUDevice` and writes all mip levels, layers, and faces into it. Pass the device either as an argument or as `preinitializedWebGPUDevice` when creating the module. No `LoadWGPU` call is needed on WebAssembly.

```js
import createRisKtx2Module from "./ris_ktx2.mjs";

const adapter = await navigator.gpu.requestAdapter();
const device = await adapter.requestDevice();

// Either pass the device once when creating the module...
const mod = await createRisKtx2Module({ preinitializedWebGPUDevice: device });
// ...or pass it to each upload: tex.wgpuUpload(device)

const tex = mod.Ktx2Texture.createFromMemory(ktx2Bytes);
if (tex.needsTranscoding()) {
    tex.transcodeBasis(mod.TranscodeFormat.RGBA32, mod.TranscodeFlags.None.value);
}

// result: { error, object, target, ktxError }
//   error    KtxErrorCode value, 0 (KtxErrorCode.Success) on success
//   object   the created GPUTexture, or null on failure
//   target   "1d", "2d", "2d-array", "3d", "cube", or "cube-array"
//   ktxError KtxErrorCode returned by the upload (KtxErrorCode.Success on success)
const result = tex.wgpuUpload();
if (result.error !== 0) throw new Error("wgpuUpload failed: " + result.error);
const gpuTexture = result.object;
tex.delete();
```

`wgpuUpload(device, usage)` also accepts `WGPUTextureUsage` / `GPUTextureUsage` flags as the second argument. `0` or omitted selects `TEXTURE_BINDING`; `COPY_DST` is always added. For example, pass `GPUTextureUsage.COPY_SRC | GPUTextureUsage.TEXTURE_BINDING` to read the texture back with `copyTextureToBuffer`. `wgpuUpload(null, usage)` uses `preinitializedWebGPUDevice`. Without a device argument and without `preinitializedWebGPUDevice`, or before transcoding a Basis texture, `wgpuUpload()` returns `{ error: 10, object: null, target, ktxError: KtxErrorCode.InvalidOperation }`. Compressed formats need the matching device feature (for example `texture-compression-astc`, `texture-compression-bc`, or `texture-compression-etc2`) requested in `requestDevice({ requiredFeatures })`. The module exports emdawnwebgpu's runtime object as `mod.WebGPU`. The same API is available in the multi-threaded `ris_ktx2_mt.mjs` build.

#### TypeScript

Import the module as usual; the declarations are picked up from the `.d.mts` file next to it.

```ts
import createRisKtx2Module, { type RisKtx2Module, type Ktx2Texture } from "./ris_ktx2.mjs";

const mod: RisKtx2Module = await createRisKtx2Module();
const tex: Ktx2Texture = mod.Ktx2Texture.createFromMemory(ktx2Bytes);
console.log(mod.supercompressionSchemeString(tex.getSupercompressionScheme()));
tex.iterateLevelFaces((mipLevel, face, width, height, depth, pixels) => {
    console.log(mipLevel, face, width, height, pixels.byteLength);
});
tex.delete();
```

## C# P/Invoke Usage


The API is designed to be blittable from C#. Here is a quick example:

```csharp
using System;
using System.Runtime.InteropServices;

public static class RisKtx2
{
    private const string DllName = "ris_ktx2";

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_CreateFromNamedFile(
        string filename,
        uint createFlags,
        out IntPtr newTex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ris_ktxTexture2_Destroy(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetWidth(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetHeight(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetDepth(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetNumDimensions(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_IsCompressed(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetGenerateMipmaps(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_NeedsTranscoding(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_CreateFromMemory(
        byte[] bytes,
        nuint size,
        uint createFlags,
        out IntPtr newTex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_WriteToMemory(
        IntPtr This,
        out IntPtr bytes,
        out nuint size);

    // Frees the block returned by ris_ktxTexture2_WriteToMemory (copy it with Marshal.Copy first).
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ris_ktxTexture2_FreeMemory(IntPtr bytes);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_DecodeAstc(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_ConvertCompact(IntPtr This, uint vkFormat, out IntPtr newTex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetNumLayers(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_IsArray(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetNumFaces(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_IsCubemap(IntPtr This);

    // khr_df_transfer_e: 1 = linear, 2 = sRGB.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetTransferFunction_e(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetPrimaries_e(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetPremultipliedAlpha(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetNumComponents(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_GetComponentInfo(IntPtr This, out uint numComponents, out uint componentByteLength);

    // DFD memory is owned by the texture. The first uint is the total size in bytes.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ris_ktxTexture2_GetDfd(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetDfdSize(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_GetOrientation(IntPtr This, out int x, out int y, out int z);

    // Key and value pointers are owned by the texture. String values include a trailing NUL.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_AddKVPair(IntPtr This, string key, uint valueLen, IntPtr value);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_AddKVPairString(IntPtr This, string key, string value);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_DeleteKVPair(IntPtr This, string key);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_FindValue(IntPtr This, string key, out uint pValueLen, out IntPtr pValue);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetKVPairCount(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_GetKVPair(IntPtr This, uint index, out IntPtr key, out uint keyLen, out IntPtr value, out uint valueLen);

    // Set only when the texture was loaded with KTX_TEXTURE_CREATE_RAW_KVDATA_BIT.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ris_ktxTexture2_GetKVData(IntPtr This);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxTexture2_GetKVDataLen(IntPtr This);

    // Level size: all layers/faces/slices of a level.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern UIntPtr ris_ktxTexture2_GetLevelSize(IntPtr This, uint level);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxGetFormatInfo(uint vkFormat, out ris_ktxFormatInfo outInfo);

    // Pass the proc-address function of the current GL context, e.g. SDL_GL_GetProcAddress.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxLoadOpenGL(IntPtr pfnGLGetProcAddress);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_GLUpload(
        IntPtr This,
        ref uint pTexture,   // 0 to create a new GL texture
        out uint pTarget,
        out uint pGlerror);

    // Pass the address of your WebGPU library's wgpuGetProcAddress export, e.g.
    // NativeLibrary.GetExport(NativeLibrary.Load("wgpu_native"), "wgpuGetProcAddress").
    // The library must be built against the same webgpu.h as ris_ktx2 (vendor/webgpu/webgpu.h).
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxLoadWGPU(IntPtr wgpuGetProcAddress);

    // Returns a WGPUTextureFormat, or 0 (Undefined) if the VkFormat has no WebGPU format.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ris_ktxGetWGPUTextureFormat(uint vkFormat);

    // usage: WGPUTextureUsage flags, 0 = CopyDst | TextureBinding. Release pTexture with wgpuTextureRelease.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int ris_ktxTexture2_WGPUUpload(
        IntPtr This,
        IntPtr device,        // WGPUDevice
        IntPtr queue,         // WGPUQueue
        ulong usage,
        out IntPtr pTexture); // WGPUTexture

    // The returned string is static: read it with Marshal.PtrToStringAnsi and do not free it.
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ris_ktxErrorString(int error);
}
```

### Structs for P/Invoke

Define the structs with `[StructLayout(LayoutKind.Sequential)]`:

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct ris_ktxTextureCreateInfo
{
    public uint vkFormat;
    public uint baseWidth;
    public uint baseHeight;
    public uint baseDepth;
    public uint numDimensions;
    public uint numLevels;
    public uint numLayers;
    public uint numFaces;
    public uint isArray;       // 0 or 1
    public uint generateMipmaps; // 0 or 1
}

[StructLayout(LayoutKind.Sequential)]
public struct ris_ktxBasisParams
{
    public uint compressionLevel;
    public uint qualityLevel;
    public uint normalMap;      // 0 or 1
    public uint threadCount;
    public uint uastc;          // 0 or 1
    public uint uastcFlags;     // ktx_pack_uastc_flag_bits_e
    public uint uastcRDO;       // 0 or 1
    public float uastcRDOQualityScalar;
    public uint verbose;        // 0 or 1
    [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4)]
    public char[] inputSwizzle;
    public uint maxEndpoints;
    public float endpointRDOThreshold;
    public uint maxSelectors;
    public float selectorRDOThreshold;
    public uint noEndpointRDO;  // 0 or 1
    public uint noSelectorRDO;  // 0 or 1
    public uint separateRGToRGB_A; // 0 or 1 (deprecated no-op in libktx)
    public uint preSwizzle;     // 0 or 1
    public uint uastcRDODictSize;
    public float uastcRDOMaxSmoothBlockErrorScale;
    public float uastcRDOMaxSmoothBlockStdDev;
    public uint uastcRDODontFavorSimplerModes; // 0 or 1
    public uint uastcRDONoMultithreading;      // 0 or 1
}

[StructLayout(LayoutKind.Sequential)]
public struct ris_ktxAstcParams
{
    public uint qualityLevel;   // ktx_pack_astc_quality_levels_e
    public uint verbose;        // 0 or 1
    public uint blockDimension; // ktx_pack_astc_block_dimension_e
    [MarshalAs(UnmanagedType.ByValArray, SizeConst = 4)]
    public char[] inputSwizzle;
    public uint mode;           // ktx_pack_astc_encoder_mode_e
    public uint normalMap;      // 0 or 1
    public uint threadCount;    // 0 is treated as 1
    public uint perceptual;     // 0 or 1
}

[StructLayout(LayoutKind.Sequential)]
public struct ris_ktxFormatInfo
{
    public uint blockWidth;
    public uint blockHeight;
    public uint blockDepth;
    public uint bytesPerBlock;
}
```

> **Note on `size_t`**: On 64-bit platforms `size_t` is 8 bytes. Use `UIntPtr` or `nuint` in C# for parameters like `ris_ktxTexture2_GetDataSize` and `ris_ktxTexture2_GetImageSize`.

> **Note on `bool` fields**: All boolean fields in structs are `uint32_t` (0 = false, 1 = true) to avoid C++ `bool` / C# `bool` size mismatches during P/Invoke.

## Logging

Debug logging is **disabled by default** to avoid file I/O overhead and log file proliferation in production.

You can enable it in two ways:

### 1. Environment variable
Set `RIS_KTX2_ENABLE_LOGGING=1` before running your application. The library will auto-initialize logging on the first API call that needs it.

```bash
export RIS_KTX2_ENABLE_LOGGING=1
./your_app
```

### 2. Explicit API call
Call `ris_ktxTexture2_EnableLogging` before any other API call. You can optionally specify a custom log file path; pass `nullptr` for the default (`ris_ktx2.log`).

```csharp
[DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
public static extern void ris_ktxTexture2_EnableLogging(string logFilePath);

// Enable logging with default file
RisKtx2.ris_ktxTexture2_EnableLogging(null);
```

Check whether logging is active:

```csharp
[DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
public static extern uint ris_ktxTexture2_IsLoggingEnabled();
```

## Project Structure

```
.
├── include/                          # Public C headers and C++ headers (include/ris-ktx2/)
│   ├── ris_ktx.hpp                  # Main API declarations
│   ├── ris_ktxWGPU.hpp            # WebGPU upload API
│   ├── ris_ktxVulkan.hpp            # Vulkan upload API (libktx ktxvulkan.h wrappers)
│   ├── ris_ktx_logging.hpp          # Logging API
│   ├── ris_ktxTextureCreateInfo.hpp # Blittable create-info struct
│   ├── ris_ktxBasisParams.hpp       # Blittable Basis params struct
│   ├── ris_stb_image.h              # STB Image wrapper declarations
│   └── macros.hpp                   # API_EXPORT macro (dllexport / visibility)
├── src/                              # Implementation
│   ├── ris_ktx.cpp                  # KTX wrapper implementation
│   ├── ris_ktxWGPU.cpp            # WebGPU upload implementation
│   ├── ris_ktxVulkan.cpp            # Vulkan upload implementation
│   ├── ris_ktx_logging.cpp          # Logging implementation
│   └── ris_stb_image.cpp            # STB Image wrapper implementation
├── tests/                            # Catch2 tests
│   ├── ris_ktx_tests.cpp
│   ├── ris_ktx_universal_basis_tests.cpp
│   ├── ris_ktx_edge_case_tests.cpp
│   └── test_utilities.cpp           # PNG loading helpers for tests
├── examples/                         # SDL3 + OpenGL, SDL3 + Dawn (WebGPU), SDL3 + Vulkan and Dear ImGui properties examples
├── wasm/                             # Embind bindings (embind.cpp), TypeScript declarations (ris_ktx2.d.ts), Node.js smoke test
├── scripts/                          # Build scripts per platform
├── cmake/                            # CMake modules
├── vendor/                           # Vendored headers (stb_image, webgpu)
├── CMakeLists.txt
└── vcpkg.json                        # vcpkg manifest
```

## License

Released under the [MIT License](LICENSE).

*ris-ktx2 is an independent project and is not affiliated with or endorsed by The Khronos Group. "KTX", "Khronos" and "Vulkan" are trademarks of The Khronos Group Inc.*

This project uses several open-source libraries. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for the full license text of all dependencies, including:

| Library                     | License                  | Usage                    |
|-----------------------------|--------------------------|--------------------------|
| Khronos KTX-Software        | Apache 2.0 (+ Ericsson ETC decoder, see notices) | Runtime (linked)         |
| Vulkan Headers              | Apache-2.0 OR MIT        | Compile time (headers only) |
| Zstandard (zstd)            | BSD or GPLv2             | Runtime (linked via ktx) |
| STB Image / STB Resize      | Public Domain / MIT      | Runtime (vendored headers) |
| WebGPU headers (webgpu.h)   | BSD-3-Clause             | Compile time (vendored header) |
| Catch2                      | Boost Software License 1.0 | Tests only               |

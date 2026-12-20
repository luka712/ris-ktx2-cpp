# ris-ktx2-cpp

A thin, P/Invoke-friendly C wrapper around [Khronos KTX-Software](https://github.com/KhronosGroup/KTX-Software) (libktx). It exposes a stable C ABI for creating, reading, writing, compressing (Basis Universal), and transcoding KTX2 texture files.

This library is designed to be consumed from C# via P/Invoke, but can be used from any language that supports C interop.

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
- **C++ API** (`include/ris-ktx2/`, `namespace ris_ktx2`): a thin layer that only calls the `ris_ktx*` C API. `ris_ktx2::Ktx2Texture` is a move-only RAII class that owns a `ktxTexture2*` and frees it with `ris_ktxTexture2_Destroy` in its destructor. Fallible methods return `ris_ktx2::KtxErrorCode`, an enum class matching libktx's `KTX_error_code` (no exceptions).

| Header | Contents |
|---|---|
| `ris-ktx2/ris_ktx2.hpp` | Umbrella header: `Ktx2Texture.hpp`, `Logging.hpp` and all parameter/enum headers below (not Vulkan/WGPU) |
| `ris-ktx2/Ktx2Texture.hpp` | `ris_ktx2::Ktx2Texture`, `ris_ktx2::getFormatInfo`, `ris_ktx2::loadOpenGL`, `ris_ktx2::errorString` |
| `ris-ktx2/KtxErrorCode.hpp` | `ris_ktx2::KtxErrorCode` (SUCCESS, FILE_DATA_ERROR, ..., matches KTX_error_code) |
| `ris-ktx2/TextureCreateInfo.hpp` | `ris_ktx2::TextureCreateInfo` (C++ create info, defaults set by constructor) |
| `ris-ktx2/AstcEncoderMode.hpp` | `ris_ktx2::AstcEncoderMode` (matches ktx_pack_astc_encoder_mode_e: DEFAULT, LDR, HDR, MAX) |
| `ris-ktx2/AstcParams.hpp` | `ris_ktx2::AstcParams` (C++ ASTC params, defaults set by constructor) |
| `ris-ktx2/BasisParams.hpp` | `ris_ktx2::BasisParams` (C++ Basis Universal params, defaults set by constructor) |
| `ris-ktx2/TextureCreateFlags.hpp` | `ris_ktx2::TextureCreateFlags` (NO_FLAGS, LOAD_IMAGE_DATA, RAW_KV_DATA, SKIP_KV_DATA, CHECK_GLTF_BASISU; combine with bitwise OR) |
| `ris-ktx2/TextureCreateStorage.hpp` | `ris_ktx2::TextureCreateStorage` (NO_STORAGE, ALLOC_STORAGE) |
| `ris-ktx2/TranscodeFormat.hpp` | `ris_ktx2::TranscodeFormat` (matches ktx_transcode_fmt_e, e.g. RGBA32, BC7_RGBA, ASTC_4X4_RGBA) |
| `ris-ktx2/TranscodeFlags.hpp` | `ris_ktx2::TranscodeFlags` (NONE, PVRTC_DECODE_TO_NEXT_POW2, TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS, HIGH_QUALITY; combine with bitwise OR) |
| `ris-ktx2/UastcFlags.hpp` | `ris_ktx2::UastcFlags` (LEVEL_FASTEST..LEVEL_VERY_SLOW, FAVOR_UASTC_ERROR, FAVOR_BC7_ERROR, ETC1 hints; matches ktx_pack_uastc_flag_bits_e) |
| `ris-ktx2/SupercompressionScheme.hpp` | `ris_ktx2::SupercompressionScheme` (NONE, BASIS_LZ, ZSTD, ZLIB; matches ktxSupercmpScheme) |
| `ris-ktx2/ColorModel.hpp` | `ris_ktx2::ColorModel` (matches khr_df_model_e, e.g. RGB_SDA, ETC1S, UASTC) |
| `ris-ktx2/TransferFunction.hpp` | `ris_ktx2::TransferFunction` (matches khr_df_transfer_e, e.g. LINEAR, SRGB) |
| `ris-ktx2/Primaries.hpp` | `ris_ktx2::Primaries` (matches khr_df_primaries_e, e.g. BT709, SRGB, DISPLAY_P3) |
| `ris-ktx2/Logging.hpp` | `ris_ktx2::enableLogging`, `ris_ktx2::isLoggingEnabled` |
| `ris-ktx2/Vulkan.hpp` | `ris_ktx2::createVulkanDeviceInfo[Ex]`, `ris_ktx2::constructVulkanDeviceInfo[Ex]`, `ris_ktx2::destructVulkanDeviceInfo`, `ris_ktx2::destroyVulkanDeviceInfo`, `ris_ktx2::vkUpload[Ex]`, `ris_ktx2::destructVulkanTexture` |
| `ris-ktx2/WGPU.hpp` | `ris_ktx2::loadWGPU`, `ris_ktx2::getWGPUTextureFormat`, `ris_ktx2::wgpuUpload` |

The C++ API creates textures from `ris_ktx2::TextureCreateInfo`, whose constructor sets the same defaults as `ris_ktxTextureCreateInfo_InitDefaults()` (vkFormat = VK_FORMAT_UNDEFINED, baseWidth/baseHeight = 0, baseDepth = 1, numDimensions = 2, numLevels/numLayers/numFaces = 1, isArray/generateMipmaps = false); it is converted to `ris_ktxTextureCreateInfo` internally. `ris_ktx2::AstcParams` does the same for `ris_ktxAstcParams` (qualityLevel = FASTEST, verbose = false, blockDimension = 4x4, inputSwizzle = "RGBA", mode = `AstcEncoderMode::DEFAULT`, normalMap = false, threadCount = 0, perceptual = false). `transcodeBasis` takes `ris_ktx2::TranscodeFormat` and `ris_ktx2::TranscodeFlags` (default `TranscodeFlags::NONE`). `ris_ktx2::BasisParams` (with `ris_ktx2::UastcFlags`) mirrors `ris_ktxBasisParams` with zero-initialized defaults matching `ris_ktxBasisParams_InitDefaults()`. `ris_ktxFormatInfo` is shared by both layers.

```cpp
#include <ris-ktx2/ris_ktx2.hpp>

ris_ktx2::Ktx2Texture texture("texture.ktx2", ris_ktx2::TextureCreateFlags::LOAD_IMAGE_DATA);
ris_ktx2::KtxErrorCode result = texture.getLastError();
if (result == ris_ktx2::KtxErrorCode::SUCCESS && texture.needsTranscoding())
    result = texture.transcodeBasis(ris_ktx2::TranscodeFormat::RGBA32);
if (result != ris_ktx2::KtxErrorCode::SUCCESS)
    std::printf("Failed: %s\n", ris_ktx2::errorString(result));
// texture is destroyed automatically when it goes out of scope.
```

Like the C# `Ktx2Texture`, textures are created with constructors: `Ktx2Texture(const char* filePath, createFlags)`, `Ktx2Texture(const TextureCreateInfo&, TextureCreateStorage storageAllocation = TextureCreateStorage::ALLOC_STORAGE)` and `Ktx2Texture(const uint8_t* bytes, size_t size, createFlags)`. Constructors do not throw: on failure `isValid()` is `false` and `getLastError()` returns the `KtxErrorCode`. The `ktxTexture2*` is private; `ris_ktx2::wgpuUpload` and `ris_ktx2::vkUpload[Ex]` access it as friends.

```cpp
ris_ktx2::Ktx2Texture texture("texture.ktx2");
if (!texture.isValid())
    std::printf("Failed: %s\n", ris_ktx2::errorString(texture.getLastError()));

ris_ktx2::TextureCreateInfo info; // defaults set by the constructor
info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
info.baseWidth = 256;
info.baseHeight = 256;
ris_ktx2::Ktx2Texture created(info, ris_ktx2::TextureCreateStorage::ALLOC_STORAGE);
```

## WebAssembly (Emscripten / Embind)

The C++ API can be compiled to WebAssembly as an ES module (`ris_ktx2.mjs` + `ris_ktx2.wasm`) using Emscripten and Embind for browser, Web Worker, and Node.js JavaScript/TypeScript consumers.

- Vulkan is omitted (`RIS_KTX2_NO_VULKAN`); WebGPU and WebGL texture uploads are handled in JavaScript (`RIS_KTX2_NO_WGPU`).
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

Outputs land in `cmake-build-wasm-release/`: `ris_ktx2.mjs`, `ris_ktx2.wasm`, and `libris_ktx2.a`. For an opt-in multi-threaded (`-pthread`) variant (`ris_ktx2_mt.mjs` + `ris_ktx2_mt.wasm`, requires cross-origin isolation with COOP/COEP headers and `SharedArrayBuffer`), use the `wasm-mt-release` preset (`-DRIS_KTX2_WASM_PTHREADS=ON` with `vcpkg-triplets/wasm32-emscripten-mt.cmake`). Pass `-DRIS_KTX2_WASM_EMIT_TSD=ON` to also emit `ris_ktx2.d.ts` (requires `tsc` installed in `$EMSDK/upstream/emscripten`).

Run the Node.js smoke test:

```bash
node wasm/smoke_test.mjs cmake-build-wasm-release/ris_ktx2.mjs
```

### JavaScript / TypeScript Usage

```js
import createRisKtx2Module from "./ris_ktx2.mjs";

const mod = await createRisKtx2Module();
const tex = mod.Ktx2Texture.createFromMemory(ktx2Bytes); // Uint8Array
if (tex.isValid() && tex.needsTranscoding()) {
    tex.transcodeBasis(mod.TranscodeFormat.BC7_RGBA, mod.TranscodeFlags.HIGH_QUALITY.value);
}
const data = tex.getData(); // Uint8Array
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
├── include/                          # Public C headers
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

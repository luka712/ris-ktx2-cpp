# Changelog

## [Unreleased]

## [0.2.0] - 2026-12-28

- Dear ImGui example (`examples/imgui_properties`) that lists KTX2 properties and shows a 2D preview.
- C++ API (`include/ris-ktx2/`, namespace `ris_ktx2`) with the RAII class `Ktx2Texture`.
- WebAssembly builds with Embind: single-threaded `ris_ktx2` and multi-threaded `ris_ktx2_mt`, with TypeScript declarations, WebGL `glUpload()` and WebGPU `wgpuUpload()`.
- Stream and stdio I/O, deferred loading, level/face iterators, DFD setters, video texture info and name strings for supercompression schemes and transcode formats.
- Windows shared-library consumers perform FILE* I/O in the caller so the static-CRT DLL does not use a consumer-owned stdio stream.

## [0.1.0] - 2026-12-12

- Pure C API (`ris_` + libktx function name) over Khronos libktx 4.4.2 for loading, creating, reading, writing, compressing (Basis Universal, ASTC) and transcoding KTX2 textures.
- Load from and write to memory.
- Texture info getters: dimensions, depth, layers, faces, cube maps, compression, orientation, format info and `ris_ktxTexture2_GetLevelSize`.
- Key/value metadata read and write, and DFD access.
- Upload helpers for OpenGL, Vulkan and WebGPU (WGPU), including cube maps.
- SDL3 examples for OpenGL, WebGPU and Vulkan.
- GitHub Actions publish workflow with prebuilt libraries for Linux x64 and arm64, Windows x64 and arm64, macOS arm64, iOS and Android.

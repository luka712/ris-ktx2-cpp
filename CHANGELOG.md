# Changelog

## [Unreleased]

- Dear ImGui example (`examples/imgui_properties`) that lists KTX2 properties and shows a 2D preview.

## [0.1.0] - 2026-12-12

- Pure C API (`ris_` + libktx function name) over Khronos libktx 4.4.2 for loading, creating, reading, writing, compressing (Basis Universal, ASTC) and transcoding KTX2 textures.
- Load from and write to memory.
- Texture info getters: dimensions, depth, layers, faces, cube maps, compression, orientation, format info and `ris_ktxTexture2_GetLevelSize`.
- Key/value metadata read and write, and DFD access.
- Upload helpers for OpenGL, Vulkan and WebGPU (WGPU), including cube maps.
- SDL3 examples for OpenGL, WebGPU and Vulkan.
- GitHub Actions publish workflow with prebuilt libraries for Linux x64 and arm64, Windows x64 and arm64, macOS arm64, iOS and Android.

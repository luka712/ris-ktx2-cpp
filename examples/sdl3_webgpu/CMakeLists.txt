# SDL3 + WebGPU example (Dawn).
find_package(Dawn CONFIG REQUIRED)
add_executable(sdl3_webgpu main.cpp webgpu.cpp)
target_link_libraries(sdl3_webgpu PRIVATE ris_ktx2 SDL3::SDL3 dawn::webgpu_dawn)
target_compile_definitions(sdl3_webgpu PRIVATE RIS_KTX2_EXAMPLE_ASSET="${RIS_KTX2_EXAMPLE_ASSET}")

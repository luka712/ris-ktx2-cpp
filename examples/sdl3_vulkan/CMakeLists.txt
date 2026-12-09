# SDL3 + Vulkan example. volk resolves the Vulkan functions through SDL's vkGetInstanceProcAddr,
# so neither the example nor ris_ktx2 links the Vulkan loader.
find_package(volk CONFIG REQUIRED)
add_executable(sdl3_vulkan main.cpp vulkan.cpp)
target_link_libraries(sdl3_vulkan PRIVATE ris_ktx2 SDL3::SDL3 volk::volk)
target_compile_definitions(sdl3_vulkan PRIVATE RIS_KTX2_EXAMPLE_ASSET="${RIS_KTX2_EXAMPLE_ASSET}")

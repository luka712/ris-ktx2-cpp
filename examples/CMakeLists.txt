# Example programs, see RIS_KTX2_BUILD_EXAMPLES, RIS_KTX2_BUILD_WEBGPU_EXAMPLE,
# RIS_KTX2_BUILD_VULKAN_EXAMPLE and RIS_KTX2_BUILD_IMGUI_EXAMPLE in the top-level CMakeLists.txt.
find_package(SDL3 CONFIG REQUIRED)

# Default .ktx2 file the examples load when no path is passed on the command line.
set(RIS_KTX2_EXAMPLE_ASSET "${PROJECT_SOURCE_DIR}/test_files/test_basis_uastc.ktx2")

if(RIS_KTX2_BUILD_EXAMPLES)
    add_subdirectory(sdl3_opengl)
endif()

if(RIS_KTX2_BUILD_WEBGPU_EXAMPLE)
    add_subdirectory(sdl3_webgpu)
endif()

if(RIS_KTX2_BUILD_VULKAN_EXAMPLE)
    add_subdirectory(sdl3_vulkan)
endif()

if(RIS_KTX2_BUILD_IMGUI_EXAMPLE)
    add_subdirectory(imgui_properties)
endif()

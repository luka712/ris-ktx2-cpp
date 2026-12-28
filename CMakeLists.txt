cmake_minimum_required(VERSION 3.30)

# Examples need SDL3 (and Dawn) from vcpkg features, which have to be selected before project().
option(RIS_KTX2_BUILD_EXAMPLES "Build the SDL3 + OpenGL example (examples/sdl3_opengl)" OFF)
option(RIS_KTX2_BUILD_WEBGPU_EXAMPLE "Build the SDL3 + Dawn WebGPU example (examples/sdl3_webgpu); Dawn takes long to build" OFF)
option(RIS_KTX2_BUILD_VULKAN_EXAMPLE "Build the SDL3 + Vulkan example (examples/sdl3_vulkan)" OFF)
option(RIS_KTX2_BUILD_IMGUI_EXAMPLE "Build the SDL3 + Dear ImGui KTX2 properties example (examples/imgui_properties)" OFF)
if(RIS_KTX2_BUILD_EXAMPLES)
    list(APPEND VCPKG_MANIFEST_FEATURES "examples")
endif()
if(RIS_KTX2_BUILD_WEBGPU_EXAMPLE)
    list(APPEND VCPKG_MANIFEST_FEATURES "webgpu-example")
endif()
if(RIS_KTX2_BUILD_VULKAN_EXAMPLE)
    list(APPEND VCPKG_MANIFEST_FEATURES "vulkan-example")
endif()
if(RIS_KTX2_BUILD_IMGUI_EXAMPLE)
    list(APPEND VCPKG_MANIFEST_FEATURES "imgui-example")
endif()
# The ktx overlay port used by the Emscripten presets builds libktx without OpenGL upload
# unless its "gl" feature is requested; ris_ktx2_wasm needs it for Ktx2Texture.glUpload().
if(DEFINED VCPKG_TARGET_TRIPLET AND VCPKG_TARGET_TRIPLET MATCHES "emscripten")
    list(APPEND VCPKG_MANIFEST_FEATURES "gl")
endif()

project(ris_ktx2
        VERSION 0.1.0
        DESCRIPTION "Thin C ABI wrapper around Khronos KTX-Software (libktx) and C++ library"
        HOMEPAGE_URL "https://github.com/luka712/ris-ktx2-cpp"
        LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
if(EMSCRIPTEN)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Static library required for Emscripten" FORCE)
elseif(NOT DEFINED BUILD_SHARED_LIBS)
    # The library is primarily consumed through P/Invoke, so default to shared.
    set(BUILD_SHARED_LIBS ON)
endif()

if(EMSCRIPTEN)
    set(_RIS_KTX2_DEFAULT_BUILD_TESTS OFF)
else()
    set(_RIS_KTX2_DEFAULT_BUILD_TESTS ${PROJECT_IS_TOP_LEVEL})
endif()

option(RIS_KTX2_BUILD_TESTS "Build the Catch2 test executable" ${_RIS_KTX2_DEFAULT_BUILD_TESTS})
option(RIS_KTX2_BUILD_WASM "Build the Embind WebAssembly ES module (wasm/embind.cpp)" ${EMSCRIPTEN})
option(RIS_KTX2_WASM_PTHREADS "Enable Emscripten pthreads (-pthread, SharedArrayBuffer) for ris_ktx2_mt" OFF)
option(RIS_KTX2_INSTALL "Generate install rules" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
if(EMSCRIPTEN)
    # KtxConfig.cmake calls find_dependency(Threads); satisfy it for single-threaded Emscripten builds.
    set(CMAKE_HAVE_LIBC_PTHREAD 1 CACHE INTERNAL "Emscripten single-threaded build")
    # Emscripten does not ship clang-scan-deps for C++20 module scanning.
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()
find_package(Ktx CONFIG REQUIRED)
find_package(VulkanHeaders CONFIG REQUIRED) # Vulkan types only, the loader is never linked

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------
set(TARGET_NAME ris_ktx2)

file(GLOB_RECURSE LIB_SRC_FILES CONFIGURE_DEPENDS src/*.cpp)
if(EMSCRIPTEN)
    # Vulkan is unsupported on Emscripten. WebGPU upload uses emdawnwebgpu (--use-port=emdawnwebgpu),
    # and WebGL upload is exposed through Embind glUpload().
    list(FILTER LIB_SRC_FILES EXCLUDE REGEX "src/(ris_ktxVulkan|cpp/vulkan)\.cpp$")
endif()
add_library(${TARGET_NAME} ${LIB_SRC_FILES})
add_library(ris_ktx2::ris_ktx2 ALIAS ${TARGET_NAME})

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_20)

target_include_directories(${TARGET_NAME}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/vendor>" # webgpu/webgpu.h, included by ris_ktxWGPU.hpp
)

target_link_libraries(${TARGET_NAME}
        PUBLIC
            Vulkan::Headers
)

if(BUILD_SHARED_LIBS)
    # Public headers include <ktx.h>, but consumers must not link libktx themselves:
    # it is already part of the shared library.
    target_link_libraries(${TARGET_NAME} PUBLIC $<COMPILE_ONLY:KTX::ktx> PRIVATE KTX::ktx)
else()
    target_link_libraries(${TARGET_NAME} PUBLIC KTX::ktx)
endif()

if(BUILD_SHARED_LIBS)
    target_compile_definitions(${TARGET_NAME} PRIVATE RIS_KTX2_BUILDING)
else()
    target_compile_definitions(${TARGET_NAME} PUBLIC RIS_KTX2_STATIC)
endif()

if(EMSCRIPTEN)
    target_compile_definitions(${TARGET_NAME} PUBLIC RIS_KTX2_NO_VULKAN)
    # emdawnwebgpu provides <webgpu/webgpu.h> implemented on the browser WebGPU API.
    target_compile_options(${TARGET_NAME} PUBLIC "--use-port=emdawnwebgpu")
    target_link_options(${TARGET_NAME} INTERFACE "--use-port=emdawnwebgpu")
    if(RIS_KTX2_WASM_PTHREADS)
        target_compile_options(${TARGET_NAME} PUBLIC "-pthread")
        target_link_options(${TARGET_NAME} INTERFACE "-pthread")
    endif()
endif()

set_target_properties(${TARGET_NAME} PROPERTIES EXPORT_NAME ris_ktx2)
if(NOT ANDROID AND NOT EMSCRIPTEN) # Android packaging requires a plain libris_ktx2.so (no versioned soname)
    set_target_properties(${TARGET_NAME} PROPERTIES
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR})
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(RIS_KTX2_BUILD_TESTS)
    find_package(Catch2 CONFIG REQUIRED)

    set(TESTS_NAME ${TARGET_NAME}_tests)
    file(GLOB TEST_SRC_FILES CONFIGURE_DEPENDS tests/*.cpp)

    add_executable(${TESTS_NAME} ${TEST_SRC_FILES})
    target_link_libraries(${TESTS_NAME} PRIVATE
            ${TARGET_NAME}
            KTX::ktx        # the tests call libktx directly; ris_ktx2 does not re-export it when built shared
            Catch2::Catch2
            Catch2::Catch2WithMain
    )

    # Tests load their input files relative to the working directory.
    file(COPY test_files DESTINATION ${CMAKE_BINARY_DIR})
endif()

# ---------------------------------------------------------------------------
# WebAssembly (Embind ES Module)
# ---------------------------------------------------------------------------
if(EMSCRIPTEN AND RIS_KTX2_BUILD_WASM)
    add_executable(ris_ktx2_wasm wasm/embind.cpp)
    target_link_libraries(ris_ktx2_wasm PRIVATE ${TARGET_NAME})
    if(RIS_KTX2_WASM_PTHREADS)
        set(_RIS_KTX2_WASM_OUTPUT_NAME "ris_ktx2_mt")
    else()
        set(_RIS_KTX2_WASM_OUTPUT_NAME "ris_ktx2")
    endif()
    set_target_properties(ris_ktx2_wasm PROPERTIES
            OUTPUT_NAME "${_RIS_KTX2_WASM_OUTPUT_NAME}"
            SUFFIX ".mjs"
    )
    target_link_options(ris_ktx2_wasm PRIVATE
            "-lembind"
            "-sMODULARIZE=1"
            "-sEXPORT_ES6=1"
            "-sEXPORT_NAME=createRisKtx2Module"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sENVIRONMENT=web,worker"
            "-sDYNAMIC_EXECUTION=0"
            # WebGL upload: accept Module.preinitializedWebGLContext, support WebGL 1 and 2,
            # expose full GLES3 entry points, and export the GL runtime object (GL.textures).
            "-sGL_PREINITIALIZED_CONTEXT=1"
            "-sMIN_WEBGL_VERSION=1"
            "-sMAX_WEBGL_VERSION=2"
            "-sFULL_ES3=1"
            "-sGL_ENABLE_GET_PROC_ADDRESS=1"
            # WebGPU is emdawnwebgpu's runtime object (WebGPU.importJsDevice / WebGPU.getJsObject).
            "-sEXPORTED_RUNTIME_METHODS=GL,WebGPU"
            "--use-port=emdawnwebgpu"
    )
    if(RIS_KTX2_WASM_PTHREADS)
        target_link_options(ris_ktx2_wasm PRIVATE
                "-pthread"
                "-sMAXIMUM_MEMORY=2GB"
                "-sPTHREAD_POOL_SIZE=Math.min(navigator.hardwareConcurrency||4,8)"
                "-sPTHREAD_POOL_SIZE_STRICT=0"
        )
    endif()
    # TypeScript declarations: wasm/ris_ktx2.d.ts is copied next to the outputs as
    # ris_ktx2.d.ts (single-threaded) or ris_ktx2_mt.d.ts (pthreads). The .d.mts copies are what
    # TypeScript looks up for imports of the .mjs files.
    set(_RIS_KTX2_WASM_DTS_FILES
            "${CMAKE_CURRENT_BINARY_DIR}/${_RIS_KTX2_WASM_OUTPUT_NAME}.d.ts"
            "${CMAKE_CURRENT_BINARY_DIR}/${_RIS_KTX2_WASM_OUTPUT_NAME}.d.mts")
    foreach(_RIS_KTX2_WASM_DTS ${_RIS_KTX2_WASM_DTS_FILES})
        add_custom_command(
                OUTPUT "${_RIS_KTX2_WASM_DTS}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/wasm/ris_ktx2.d.ts" "${_RIS_KTX2_WASM_DTS}"
                DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/wasm/ris_ktx2.d.ts"
                VERBATIM)
    endforeach()
    add_custom_target(ris_ktx2_wasm_dts ALL DEPENDS ${_RIS_KTX2_WASM_DTS_FILES})
endif()

# ---------------------------------------------------------------------------
# Examples
# ---------------------------------------------------------------------------
if(RIS_KTX2_BUILD_EXAMPLES OR RIS_KTX2_BUILD_WEBGPU_EXAMPLE OR RIS_KTX2_BUILD_VULKAN_EXAMPLE OR RIS_KTX2_BUILD_IMGUI_EXAMPLE)
    add_subdirectory(examples)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
if(RIS_KTX2_INSTALL)
    install(TARGETS ${TARGET_NAME}
            EXPORT ris_ktx2Targets
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

    # Public headers live in <prefix>/include/ris_ktx2/.
    install(DIRECTORY include/
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ris_ktx2
            FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
    # ris_ktxWGPU.hpp includes "webgpu/webgpu.h" next to it.
    install(FILES vendor/webgpu/webgpu.h vendor/webgpu/LICENSE
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ris_ktx2/webgpu)

    install(EXPORT ris_ktx2Targets
            NAMESPACE ris_ktx2::
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_ktx2)

    configure_package_config_file(
            cmake/ris_ktx2Config.cmake.in
            "${CMAKE_CURRENT_BINARY_DIR}/ris_ktx2Config.cmake"
            INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_ktx2)
    write_basic_package_version_file(
            "${CMAKE_CURRENT_BINARY_DIR}/ris_ktx2ConfigVersion.cmake"
            VERSION ${PROJECT_VERSION}
            COMPATIBILITY SameMajorVersion)

    install(FILES
            "${CMAKE_CURRENT_BINARY_DIR}/ris_ktx2Config.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/ris_ktx2ConfigVersion.cmake"
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_ktx2)

    install(FILES LICENSE THIRD_PARTY_NOTICES.md
            DESTINATION ${CMAKE_INSTALL_DATADIR}/ris_ktx2)
endif()

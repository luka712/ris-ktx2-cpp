# SDL3 + OpenGL 3.3 core example (glad loader).
find_package(glad CONFIG REQUIRED)
add_executable(sdl3_opengl main.cpp opengl.cpp)
target_link_libraries(sdl3_opengl PRIVATE ris_ktx2 SDL3::SDL3 glad::glad)
target_compile_definitions(sdl3_opengl PRIVATE RIS_KTX2_EXAMPLE_ASSET="${RIS_KTX2_EXAMPLE_ASSET}")

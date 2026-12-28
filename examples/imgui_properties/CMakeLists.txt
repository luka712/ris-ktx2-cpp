# SDL3 + OpenGL 3.3 core + Dear ImGui example that inspects KTX2 properties.
find_package(glad CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(imgui_properties main.cpp)
target_link_libraries(imgui_properties PRIVATE ris_ktx2 SDL3::SDL3 glad::glad imgui::imgui OpenGL::GL)
target_compile_definitions(imgui_properties PRIVATE RIS_KTX2_EXAMPLE_ASSET="${RIS_KTX2_EXAMPLE_ASSET}")

// examples/sdl3_opengl/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_GLUpload and draws it on a fullscreen quad
// (OpenGL 3.3 core). Usage: sdl3_opengl [file.ktx2]

#include <glad/glad.h> // before any other GL header
#include "ris_ktx.hpp"
#include <SDL3/SDL.h>
#include <cstdio>

// Fullscreen quad from gl_VertexID (two triangles, no vertex buffer).
static const char* s_vertexShader = R"(#version 330 core
out vec2 vUv;
void main()
{
    vec2 p[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1));
    vUv = p[gl_VertexID] * vec2(0.5, -0.5) + 0.5; // KTX2 rows start at the top
    gl_Position = vec4(p[gl_VertexID], 0.0, 1.0);
}
)";

static const char* s_fragmentShader = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uTexture;
void main()
{
    fragColor = texture(uTexture, vUv);
}
)";

/**
 * @brief Compile one shader stage and print the info log on failure.
 * @param type   GL_VERTEX_SHADER or GL_FRAGMENT_SHADER.
 * @param source GLSL source.
 * @return The shader name, or 0 on failure.
 * @note AI-generated documentation.
 */
static GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile failed: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

/**
 * @brief Open a window, load the .ktx2 from argv[1] (or the default asset) and draw it until the window is closed.
 * @note AI-generated documentation.
 */
int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : RIS_KTX2_EXAMPLE_ASSET;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

    SDL_Window* window = SDL_CreateWindow("ris_ktx2 - SDL3 OpenGL", 800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (window == nullptr)
    {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (context == nullptr || !gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
    {
        std::fprintf(stderr, "OpenGL 3.3 core context failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    // Load the texture and transcode Basis Universal data to plain RGBA8, which every GL 3.3 driver supports.
    ktxTexture2* ktx = nullptr;
    KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
    if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
        result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);
    if (result == KTX_SUCCESS)
        result = ris_ktxLoadOpenGL(reinterpret_cast<PFNGLGETPROCADDRESS>(SDL_GL_GetProcAddress));

    uint32_t texture = 0;
    uint32_t target = 0;
    uint32_t glError = 0;
    if (result == KTX_SUCCESS)
        result = ris_ktxTexture2_GLUpload(ktx, &texture, &target, &glError);
    if (result != KTX_SUCCESS)
    {
        std::fprintf(stderr, "Loading '%s' failed: %s (GL error 0x%x)\n", path, ris_ktxErrorString(result), glError);
        if (ktx) ris_ktxTexture2_Destroy(ktx);
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
                ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
    ris_ktxTexture2_Destroy(ktx);

    glBindTexture(target, texture);
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // works with or without mipmaps
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLuint vs = compileShader(GL_VERTEX_SHADER, s_vertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, s_fragmentShader);
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint vao = 0;
    glGenVertexArrays(1, &vao); // core profile needs a bound VAO even without attributes

    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
        }

        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(program); // uTexture defaults to texture unit 0
        glBindVertexArray(vao);
        glBindTexture(target, texture);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        SDL_GL_SwapWindow(window);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glDeleteTextures(1, &texture);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

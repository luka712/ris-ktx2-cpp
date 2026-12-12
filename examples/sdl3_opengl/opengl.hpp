// examples/sdl3_opengl/opengl.hpp
// SDL3 window + OpenGL 3.3 core context, and a fullscreen-quad program for displaying a texture.
#pragma once

#include <glad/glad.h>
#include <SDL3/SDL.h>

struct OpenGLApp
{
	SDL_Window* window = nullptr;
	SDL_GLContext context = nullptr;
	GLuint program = 0;
	GLuint vao = 0;
};

/**
 * @brief Create an SDL window with an OpenGL 3.3 core context, load glad, and build the quad program.
 * @param app   Filled on success; destroy with openGL_Shutdown().
 * @param title Window title.
 * @param width Initial window width in pixels.
 * @param height Initial window height in pixels.
 * @return true on success.
 */
bool openGL_Init(OpenGLApp* app, const char* title, int width, int height);

/**
 * @brief Destroy GL resources, the context, and the window. Safe to call on a partially initialized app.
 */
void openGL_Shutdown(OpenGLApp* app);

/**
 * @brief Clear the framebuffer and draw @p texture on a fullscreen quad (sampler unit 0).
 */
void openGL_DrawTexture(OpenGLApp* app, GLuint texture, GLenum target);

/**
 * @brief Swap the window's back buffer.
 */
void openGL_Present(OpenGLApp* app);

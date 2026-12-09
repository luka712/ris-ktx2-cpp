// examples/sdl3_opengl/main.cpp
// Loads a .ktx2 file, uploads it with ris_ktxTexture2_GLUpload and draws it on a fullscreen quad
// (OpenGL 3.3 core). Usage: sdl3_opengl [file.ktx2]

#include "opengl.hpp"
#include "ris_ktx.hpp"
#include <SDL3/SDL.h>
#include <cstdio>

/**
 * @brief Open a window, load the .ktx2 from argv[1] (or the default asset) and draw it until the window is closed.
 */
int main(int argc, char** argv)
{
	const char* path = argc > 1 ? argv[1] : RIS_KTX2_EXAMPLE_ASSET;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	OpenGLApp gl = {};
	if (!openGL_Init(&gl, "ris_ktx2 - SDL3 OpenGL", 800, 600))
	{
		SDL_Quit();
		return 1;
	}

	// Load the texture and transcode Basis Universal data to plain RGBA8, which every GL 3.3 driver supports.
	ktxTexture2* ktx = nullptr;
	KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
	if (result == KTX_SUCCESS && ris_ktxTexture2_NeedsTranscoding(ktx))
		result = ris_ktxTexture2_TranscodeBasis(ktx, KTX_TTF_RGBA32, 0);
	if (result == KTX_SUCCESS)
		result = ris_ktxLoadOpenGL(reinterpret_cast<PFNGLGETPROCADDRESS>(SDL_GL_GetProcAddress));

	GLuint texture = 0;
	GLenum target = 0;
	GLenum glError = 0;
	if (result == KTX_SUCCESS)
		result = ris_ktxTexture2_GLUpload(ktx, &texture, &target, &glError);
	if (result != KTX_SUCCESS)
	{
		std::fprintf(stderr, "Loading '%s' failed: %s (GL error 0x%x)\n", path, ris_ktxErrorString(result), glError);
		if (ktx) ris_ktxTexture2_Destroy(ktx);
		openGL_Shutdown(&gl);
		SDL_Quit();
		return 1;
	}
	std::printf("Loaded '%s' (%ux%u, %u levels)\n", path, ris_ktxTexture2_GetWidth(ktx),
	            ris_ktxTexture2_GetHeight(ktx), ris_ktxTexture2_GetNumLevels(ktx));
	ris_ktxTexture2_Destroy(ktx);

	glBindTexture(target, texture);

	bool running = true;
	while (running)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_QUIT) running = false;
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
		}

		openGL_DrawTexture(&gl, texture, target);
		openGL_Present(&gl);
	}

	glDeleteTextures(1, &texture);
	openGL_Shutdown(&gl);
	SDL_Quit();
	return 0;
}

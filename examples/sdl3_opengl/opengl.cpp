// examples/sdl3_opengl/opengl.cpp

#include "opengl.hpp"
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
 * @brief Link the fullscreen-quad program from the embedded GLSL sources.
 * @return Program name, or 0 on failure.
 */
static GLuint createQuadProgram()
{
	GLuint vs = compileShader(GL_VERTEX_SHADER, s_vertexShader);
	GLuint fs = compileShader(GL_FRAGMENT_SHADER, s_fragmentShader);
	if (vs == 0 || fs == 0)
	{
		glDeleteShader(vs);
		glDeleteShader(fs);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glDeleteShader(vs);
	glDeleteShader(fs);

	GLint ok = 0;
	glGetProgramiv(program, GL_LINK_STATUS, &ok);
	if (!ok)
	{
		char log[1024] = {};
		glGetProgramInfoLog(program, sizeof(log), nullptr, log);
		std::fprintf(stderr, "Shader link failed: %s\n", log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

bool openGL_Init(OpenGLApp* app, const char* title, int width, int height)
{
	if (app == nullptr) return false;

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#ifdef __APPLE__
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

	app->window = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (app->window == nullptr)
	{
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		return false;
	}

	app->context = SDL_GL_CreateContext(app->window);
	if (app->context == nullptr || !gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
	{
		std::fprintf(stderr, "OpenGL 3.3 core context failed: %s\n", SDL_GetError());
		openGL_Shutdown(app);
		return false;
	}
	SDL_GL_SetSwapInterval(1);

	app->program = createQuadProgram();
	if (app->program == 0)
	{
		openGL_Shutdown(app);
		return false;
	}

	glGenVertexArrays(1, &app->vao); // core profile needs a bound VAO even without attributes
	return true;
}

void openGL_Shutdown(OpenGLApp* app)
{
	if (app == nullptr) return;

	if (app->vao != 0)
	{
		glDeleteVertexArrays(1, &app->vao);
		app->vao = 0;
	}
	if (app->program != 0)
	{
		glDeleteProgram(app->program);
		app->program = 0;
	}
	if (app->context != nullptr)
	{
		SDL_GL_DestroyContext(app->context);
		app->context = nullptr;
	}
	if (app->window != nullptr)
	{
		SDL_DestroyWindow(app->window);
		app->window = nullptr;
	}
}

void openGL_DrawTexture(OpenGLApp* app, GLuint texture, GLenum target)
{
	int width = 0;
	int height = 0;
	SDL_GetWindowSizeInPixels(app->window, &width, &height);
	glViewport(0, 0, width, height);
	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glUseProgram(app->program); // uTexture defaults to texture unit 0
	glBindVertexArray(app->vao);
	glBindTexture(target, texture);
	glDrawArrays(GL_TRIANGLES, 0, 6);
}

void openGL_Present(OpenGLApp* app)
{
	SDL_GL_SwapWindow(app->window);
}

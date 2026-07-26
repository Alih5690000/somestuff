#include <cstdio>
#include <cstdlib>
#include <SDL/SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <GLES2/gl2.h>
#else
#include <GL/gl.h>
#endif

static SDL_Window* gWindow = nullptr;
static SDL_GLContext gGLContext = nullptr;
GLuint Program = 0;
GLuint vbo = 0;
const char* vertexShaderSource = R"(
attribute vec2 aPos;

void main()
{
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char* fragmentShaderSource = R"(
precision mediump float;

void main()
{
    gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compilation failed:\n%s\n", log);

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (!vertexShader || !fragmentShader)
        return 0;

    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    // Makes "aPos" use attribute location 0.
    // Remove this if you prefer glGetAttribLocation().
    glBindAttribLocation(program, 0, "aPos");

    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[512];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Program linking failed:\n%s\n", log);

        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

void DrawTriangle(GLfloat vertices[3][2],GLuint program){
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
             sizeof(vertices)*6,
             vertices,
             GL_STATIC_DRAW);
    glUseProgram(program);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        0,
        nullptr);

    glEnableVertexAttribArray(0);

    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void main_loop(void* /*arg*/) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            return;
        }
    }

    int w, h;
    SDL_GetWindowSize(gWindow, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    GLfloat triangle[][2] =
    {
        { 0.0f,  0.5f },
        {-0.5f, -0.5f },
        { 0.5f, -0.5f }
    };

    DrawTriangle(triangle, Program);

    SDL_GL_SwapWindow(gWindow);
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

#ifdef SDL_GL_CONTEXT_PROFILE_ES
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

    gWindow = SDL_CreateWindow("Emscripten SDL2 + GL example",
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               800, 600,
                               SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!gWindow) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    gGLContext = SDL_GL_CreateContext(gWindow);
    if (!gGLContext) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(gWindow);
        SDL_Quit();
        return 1;
    }

    SDL_GL_MakeCurrent(gWindow, gGLContext);

    Program = createProgram(vertexShaderSource, fragmentShaderSource);

    glGenBuffers(1, &vbo);

    SDL_GL_SetSwapInterval(1); // vsync

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(main_loop, nullptr, 0, 1);
#else
    // Simple desktop fallback loop
    while (true) {
        main_loop(nullptr);
        SDL_Delay(16);
    }
#endif

    // Cleanup (never reached in emscripten main loop, but kept for completeness)
    SDL_GL_DeleteContext(gGLContext);
    SDL_DestroyWindow(gWindow);
    SDL_Quit();
    return 0;
}
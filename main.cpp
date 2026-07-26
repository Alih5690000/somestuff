#include <cmath>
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
static GLint uMVPLocation = -1;
const char* vertexShaderSource = R"(
uniform mat4 uMVP;
attribute vec3 aPos;

void main()
{
    gl_Position = uMVP * vec4(aPos, 1.0);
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

void multiplyMatrices(GLfloat out[16], const GLfloat a[16], const GLfloat b[16])
{
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            out[j * 4 + i] =
                a[0 * 4 + i] * b[j * 4 + 0] +
                a[1 * 4 + i] * b[j * 4 + 1] +
                a[2 * 4 + i] * b[j * 4 + 2] +
                a[3 * 4 + i] * b[j * 4 + 3];
        }
    }
}

void makePerspectiveMatrix(GLfloat out[16], float fovY, float aspect, float zNear, float zFar)
{
    const float f = 1.0f / tan(fovY * 0.5f);

    out[0] = f / aspect;
    out[1] = 0.0f;
    out[2] = 0.0f;
    out[3] = 0.0f;

    out[4] = 0.0f;
    out[5] = f;
    out[6] = 0.0f;
    out[7] = 0.0f;

    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = (zFar + zNear) / (zNear - zFar);
    out[11] = -1.0f;

    out[12] = 0.0f;
    out[13] = 0.0f;
    out[14] = (2.0f * zFar * zNear) / (zNear - zFar);
    out[15] = 0.0f;
}

void makeTranslationMatrix(GLfloat out[16], float x, float y, float z)
{
    out[0] = 1.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    out[3] = 0.0f;

    out[4] = 0.0f;
    out[5] = 1.0f;
    out[6] = 0.0f;
    out[7] = 0.0f;

    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = 1.0f;
    out[11] = 0.0f;

    out[12] = x;
    out[13] = y;
    out[14] = z;
    out[15] = 1.0f;
}

void DrawTriangle(GLfloat vertices[3][3],GLuint program){
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
             sizeof(GLfloat) * 9,
             vertices,
             GL_STATIC_DRAW);
    glUseProgram(program);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(
        0,
        3,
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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    GLfloat projection[16];
    GLfloat view[16];
    GLfloat mvp[16];
    makePerspectiveMatrix(projection, 45.0f * 3.14159265f / 180.0f, (float)w / (float)h, 0.1f, 10.0f);
    makeTranslationMatrix(view, 0.0f, 0.0f, -2.0f);
    multiplyMatrices(mvp, projection, view);

    glUseProgram(Program);
    if (uMVPLocation >= 0) {
        glUniformMatrix4fv(uMVPLocation, 1, GL_FALSE, mvp);
    }

    GLfloat triangle[][3] =
    {
        { 0.0f,  0.5f ,1.f},
        {-0.5f, -0.5f ,0.5f},
        { 0.5f, -0.5f ,-0.5f}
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
    uMVPLocation = glGetUniformLocation(Program, "uMVP");

    glGenBuffers(1, &vbo);
    glEnable(GL_DEPTH_TEST);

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
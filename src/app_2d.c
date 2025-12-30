#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

#include "glew.h"
#include "SDL.h"
#include "SDL_opengl.h"

#include "mesh.c"
#include "shader.c"
#include "texture.c"
#include "matrix.c"
#include "vector3.c"

// ui
#include "font.c"
#include "MicroUI.c"
#include "ui_style.h"
#include "render.c"

// to set DPI awareness on windows
#include <shellscalingapi.h>

#define MUI_ORIGIN_ID 2021
MUI ui;
MUI_Input uiInput;

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

Vector3 *GenerateQuad(u32 x, u32 y, u32 width, u32 height)
{
    Vector3 *verts = (Vector3 *)malloc(sizeof(Vector3) * 6);

    verts[0] = (Vector3){x, y, 0},
    verts[1] = (Vector3){x + width, y, 0},
    verts[2] = (Vector3){x + width, y + height, 0},
    verts[3] = (Vector3){x, y, 0},
    verts[4] = (Vector3){x + width, y + height, 0},
    verts[5] = (Vector3){x, y + height, 0};

    return verts;
}

PushVector3(Vector3 **list, u32 *count, Vector3 v)
{
    if ((*count) == 0)
    {
        (*count)++;
        *list = (Vector3 *)malloc(sizeof(Vector3));
    }
    else
    {
        (*count)++;
        *list = (Vector3 *)realloc(*list, sizeof(Vector3) * (*count));
    }

    (*list)[(*count) - 1] = v;
}

Vector3 *GenerateQuadRounded(u32 x, u32 y, u32 width, u32 height, u32 roundness, u32 *size)
{
    Vector3 *verts = 0;
    u32 count = 0;

    if (roundness > 0)
    {
        verts = (Vector3 *)malloc(sizeof(Vector3) * 30);
        count = 30;

        Vector3 *quadA = GenerateQuad(x + roundness, y, width - (2 * roundness), roundness);
        memcpy(verts, quadA, sizeof(Vector3) * 6);
        free(quadA);

        Vector3 *quadB = GenerateQuad(x, y + roundness, roundness, height - (2 * roundness));
        memcpy(verts + 6, quadB, sizeof(Vector3) * 6);
        free(quadB);

        Vector3 *quadC = GenerateQuad(x + roundness, y + height - roundness, width - (2 * roundness), roundness);
        memcpy(verts + 12, quadC, sizeof(Vector3) * 6);
        free(quadC);

        Vector3 *quadD = GenerateQuad(x + width - roundness, y + roundness, roundness, height - (2 * roundness));
        memcpy(verts + 18, quadD, sizeof(Vector3) * 6);
        free(quadD);

        Vector3 *quadE = GenerateQuad(x + roundness, y + roundness, width - (2 * roundness), height - (2 * roundness));
        memcpy(verts + 24, quadE, sizeof(Vector3) * 6);
        free(quadE);

        Vector3 pivot = {0};
        pivot.x = x + roundness;
        pivot.y = y + roundness;

        f32 step = 90 * 4 / roundness;

        printf("step: %f\n", step);

        Vector3 start = {0};
        start.x = x + roundness;
        start.y = y;

        for (f32 ang = 270 - step; ang > (180 - step); ang -= step)
        {
            Vector3 end = {0};
            end.x = (cos(DEG2RAD(ang)) * roundness) + pivot.x;
            end.y = (sin(DEG2RAD(ang)) * roundness) + pivot.y;

            PushVector3(&verts, &count, start);
            PushVector3(&verts, &count, pivot);
            PushVector3(&verts, &count, end);

            start = end;
        }
    }
    else
    {
        verts = GenerateQuad(x, y, width, height);
        count = 6;
    }

    *size = count;

    return verts;
}

int main(int argc, char *argv[])
{
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    i32 result = SDL_Init(SDL_INIT_EVERYTHING);

    if (result < 0)
    {
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("opengl 2d demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);

    if (window == NULL)
    {
        return 1;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);

    if (context == NULL)
    {
        return 1;
    }

    glewInit();

    SDL_GL_SetSwapInterval(1);
    printf("info: openGL version supported by this platform '%s'\n", glGetString(GL_VERSION));

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    u32 size = 0;
    Vector3 *vertices = GenerateQuadRounded(20, 20, 800, 800, 10, &size);

    u32 vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // vertex position(xyz)
    u32 vertexBufferID = 0;
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * size, (float *)vertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    u32 uiShader = CreateShaderProgram("shaders/simple.vert", "shaders/simple.frag");

    glUseProgram(uiShader);

    Matrix4x4 uiProjection = CreateOrthoProjectionMatrix(SCREEN_WIDTH, 0, SCREEN_HEIGHT, 0, 0, 1);
    u32 uiProjLoc = glGetUniformLocation(uiShader, "projection");
    glUniformMatrix4fv(uiProjLoc, 1, GL_TRUE, (GLfloat *)uiProjection.mat);

    f32 color[] = {0, 0.525, 0.858};
    u32 colorLoc = glGetUniformLocation(uiShader, "color");
    glUniform3fv(colorLoc, 1, color);

    u64 performanceFreq = SDL_GetPerformanceFrequency();
    f32 deltaTime = 0.016f;

    b32 running = true;
    SDL_Event event = {0};

    b32 isWireframe = false;

    while (running)
    {
        u64 startTime = SDL_GetPerformanceCounter();

        while (SDL_PollEvent(&event))
        {
            MUI_GetInput(&uiInput, &event);

            if (event.type == SDL_QUIT)
            {
                running = false;
            }
            else if (event.type == SDL_MOUSEWHEEL)
            {
            }
            else if (event.type == SDL_KEYDOWN)
            {
                if (event.key.keysym.sym == SDLK_ESCAPE)
                {
                    running = false;
                }
                else if (event.key.keysym.sym == SDLK_TAB)
                {
                    isWireframe = !isWireframe;
                }
            }
            else if (event.type == SDL_MOUSEMOTION)
            {
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (isWireframe)
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }
        else
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        glUseProgram(uiShader);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, size);
        glBindVertexArray(0);

        SDL_GL_SwapWindow(window);

        u64 endTime = SDL_GetPerformanceCounter();
        u64 elapsed = (endTime - startTime) * 1000 / performanceFreq;
        deltaTime = (float)elapsed / 1000.0f;
    }

    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}

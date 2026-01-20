#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <float.h>

#include "glew.h"
#include "SDL.h"
#include "SDL_opengl.h"

#include "mesh.c"
#include "shader.c"
#include "texture.c"
#include "matrix.c"
#include "vector3.c"
#include "opengl_renderer.c"
#include "entity.c"
#include "util.c"
#include "ui.c"

#include <shellscalingapi.h>

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

#define STB_TRUETYPE_IMPLEMENTATION
#include "../STB/stb_truetype.h"

void create_glyph_quad_vao(u32 *vao, u32 *vbo) 
{
    glGenVertexArrays(1, vao);
    glBindVertexArray(*vao);
    glGenBuffers(1, vbo);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

u32 load_font(const u8 *filePath, stbtt_bakedchar charDatas[])
{
    FILE *file = fopen(filePath, "rb");

    if (file == NULL)
    {
        printf("Failed to open font file %s\n", filePath);
        return 0;
    }

    fseek(file, 0, SEEK_END);
    u64 fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);

    u8 *buffer = (u8*)malloc(fileSize);

    u64 readSize = fread(buffer, 1, fileSize, file);

    if (readSize != fileSize) {
        printf("Failed to read font file %s\n", filePath);
        return 0;
    }

    // printf("File size : %lld\n", fileSize);

    u32 size = 512;

    u8 *fontAtlas = malloc(size * size);

    stbtt_fontinfo fontInfo = {0};
    stbtt_InitFont(&fontInfo, buffer, 0);

    stbtt_BakeFontBitmap(buffer, 0, 32.0f, fontAtlas, size, size, 0, 256, charDatas);

    u32 texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, size, size, 0, GL_RED, GL_UNSIGNED_BYTE, fontAtlas);

    // stbi_write_png("font_atlas.png", size, size, 1, fontAtlas, size);

    free(buffer);
    fclose(file);

    return texture;
}

void render_text(u32 vao, u32 vbo, u32 shader, stbtt_bakedchar charDatas[], u32 fontAtlasTexture, Matrix4x4 projection, const u8* text) 
{
    glUseProgram(shader);
    u32 projLoc = glGetUniformLocation(shader, "projection");
    glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontAtlasTexture);

    glBindVertexArray(vao);

    u32 len = strlen(text);

    float x = 0;
    float y = 100;

    for(int n = 0; n < len; n++) {
        char c = text[n];
        stbtt_bakedchar bakedChar = charDatas[c];
        // printf("  %c  | (%3d, %3d) -> (%3d, %3d) | (%6.2f, %6.2f) | %6.2f\n",
        //             c,
        //             bakedChar.x0, bakedChar.y0, bakedChar.x1, bakedChar.y1,
        //             bakedChar.xoff, bakedChar.yoff,
        //             bakedChar.xadvance);

        float x0 = bakedChar.xoff + x;
        float y0 = bakedChar.yoff + y;
        float x1 = x0 + bakedChar.x1 - bakedChar.x0;
        float y1 = y0 + bakedChar.y1 - bakedChar.y0;
 
        float s0 = bakedChar.x0 / 512.0f; // Use your actual atlas size!
        float t0 = bakedChar.y0 / 512.0f;
        float s1 = bakedChar.x1 / 512.0f;
        float t1 = bakedChar.y1 / 512.0f;

        float vertices[6][4] = {
            {x0, y0, s0, t0},
            {x1, y0, s1, t0},
            {x0, y1, s0, t1},
            {x1, y0, s1, t0},
            {x0, y1, s0, t1},
            {x1, y1, s1, t1},
        };

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(float) * 6 * 4, vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);

        x += bakedChar.xadvance;
    }
    
}

int main(int argc, char *argv[])
{
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    int result = SDL_Init(SDL_INIT_EVERYTHING);

    if (result < 0)
    {
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("UI Test", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);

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
    printf("OpenGL supported version '%s'\n", glGetString(GL_VERSION));
    printf("GPU Vendor: %s\n", glGetString(GL_VENDOR));
    printf("GPU Renderer: %s\n", glGetString(GL_RENDERER));
    
    glEnable(GL_CLIP_PLANE0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    u64 startTime = 0;
    u64 endTime = 0;
    u64 performanceFreq = SDL_GetPerformanceFrequency();

    f32 deltaTime = 0.016f;

    b32 running = true;
    SDL_Event event = {0};

    // SDL_SetRelativeMouseMode(SDL_TRUE);    

    MUI ui = {0};
    MUI_Input input = {0};


    stbtt_bakedchar charDatas[256] = {0};
    // u32 fontAtlasTexture = load_font("font/OCRAEXT.TTF", charDatas);
    u32 fontAtlasTexture = load_font("font/agoestoesan.ttf", charDatas);

    printf("fontAtlasTexture: %d\n", fontAtlasTexture);

    u32 textVAO, textVBO;
    create_glyph_quad_vao(&textVAO, &textVBO);    

    u32 textShader = load_shader("shaders/text.vert", "shaders/text.frag");

    Matrix4x4 projection = CreateOrthoProjectionMatrix(SCREEN_WIDTH, 0, SCREEN_HEIGHT, 0, -1.0, 1.0f);

    while (running)
    {
        startTime = SDL_GetPerformanceCounter();

        while (SDL_PollEvent(&event))
        {
            MUI_GetInput(&ui, &event);

            if (event.type == SDL_QUIT)
            {
                running = false;
            }
            else if (event.type == SDL_MOUSEWHEEL)
            {
            }
            else if(event.type == SDL_KEYUP) {
                if (event.key.keysym.sym == SDLK_TAB) {

                }
                else if (event.key.keysym.sym == SDLK_v)
                {

                }                
            }
            else if (event.type == SDL_KEYDOWN)
            {
                if (event.key.keysym.sym == SDLK_ESCAPE)
                {
                    running = false;
                }
                else
                {
                }
            }
            else if (event.type == SDL_MOUSEMOTION)
            {
                if (event.motion.state & SDL_BUTTON_RMASK)
                {

                }
            }
        }

        MUI_BeginFrame(&ui);

        MUI_Rect rect = {0, 0, 200, 50};
        MUI_Style style = {
            .textStyle = {
                .textColor = {255, 255, 255, 255},
            },
        };

        MUI_Text(&ui, MUI_IdInit(1, 1), rect, "OpenGL", 25, style, MUI_TEXT_ALIGN_MIDDLE);

        // if(ui.bTextInput) {
        //     printf("char: %c\n", ui.textInputChar);
        // }

        // printf("mouse: %d, %d\n", ui.mouseX, ui.mouseY);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        render_text(textVAO, textVBO, textShader, charDatas, fontAtlasTexture, projection, "Hello, OpenGL text rendering is working!");

        SDL_GL_SwapWindow(window);

        endTime = SDL_GetPerformanceCounter();
        u64 elapsed = (endTime - startTime) * 1000 / performanceFreq;
        deltaTime = (f32)elapsed / 1000.0f;
    }

    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <float.h>
#include <assert.h>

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

typedef struct {
    stbtt_bakedchar charDatas[256];
    i32 ascend;
    u32 fontAtlasTexture;
    f32 fontPixelHeight;
    u32 fontAtlasSize;
} Font;

typedef struct {
    f32 x, y;
    f32 u, v;
    f32 r, g, b, a;
} UIVertex;

#define MAX_VERTEX_COUNT 1000

typedef struct {
    u32 vao;
    u32 vbo;
    u32 shader;
    Matrix4x4 projection;
    Font font;
    UIVertex *vertices;
    u32 vertexCount;
} UIRenderer;

#define RGBA(r, g, b, a) (Color){r, g, b, a}

void push_vertex(UIRenderer *renderer, UIVertex vertex) {
    assert(renderer->vertexCount < MAX_VERTEX_COUNT);
    renderer->vertices[renderer->vertexCount] = vertex;
    renderer->vertexCount++;
}

void init_ui_renderer(UIRenderer *renderer, u32 screenWidth, u32 screenHeight) {

    u32 vao = 0;
    u32 vbo = 0;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(UIVertex) * MAX_VERTEX_COUNT, NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)(2 * sizeof(f32)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)(4 * sizeof(f32)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    u32 shader = load_shader("shaders/text.vert", "shaders/text.frag");

    Matrix4x4 projection = CreateOrthoProjectionMatrix(screenWidth, 0, screenHeight, 0, -1.0, 1.0f);    

    renderer->vao = vao;
    renderer->vbo = vbo;
    renderer->shader = shader;
    renderer->projection = projection;
    renderer->vertices = (UIVertex*)malloc(sizeof(UIVertex) * MAX_VERTEX_COUNT);
    renderer->vertexCount = 0;
}

b32 load_font(const u8 *filePath, Font *font, f32 fontPixelHeight, u32 fontAtlasSize)
{
    FILE *file = fopen(filePath, "rb");

    if (file == NULL)
    {
        printf("Failed to open font file %s\n", filePath);
        return false;
    }

    fseek(file, 0, SEEK_END);
    u64 fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);

    u8 *buffer = (u8*)malloc(fileSize);

    u64 readSize = fread(buffer, 1, fileSize, file);

    if (readSize != fileSize) {
        printf("Failed to read font file %s\n", filePath);
        return false;
    }

    u8 *fontAtlas = malloc(fontAtlasSize * fontAtlasSize);

    stbtt_fontinfo fontInfo = {0};
    stbtt_InitFont(&fontInfo, buffer, 0);

    i32 descent = 0; 
    i32 lineGap = 0;
    stbtt_GetFontVMetrics(&fontInfo, &font->ascend, &descent, &lineGap);

    f32 scale = stbtt_ScaleForMappingEmToPixels(&fontInfo, fontPixelHeight);
    font->ascend = font->ascend * scale;
    
    stbtt_BakeFontBitmap(buffer, 0, fontPixelHeight, fontAtlas, fontAtlasSize, fontAtlasSize, 0, 256, font->charDatas);

    u32 texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, fontAtlasSize, fontAtlasSize, 0, GL_RED, GL_UNSIGNED_BYTE, fontAtlas);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_write_png("font_atlas.png", fontAtlasSize, fontAtlasSize, 1, fontAtlas, fontAtlasSize);

    free(buffer);
    fclose(file);

    font->fontAtlasTexture = texture;
    font->fontPixelHeight = fontPixelHeight;
    font->fontAtlasSize = fontAtlasSize;

    return true;
}

void render_text(UIRenderer *renderer, const u8* text, u32 x, u32 y, Color color, f32 fontHeight) {

    renderer->vertexCount = 0;

    Font font = renderer->font;

    u32 len = strlen(text);

    f32 scale = fontHeight / font.fontPixelHeight;

    y = y + font.ascend * scale;

    color.r /= 255.0f;
    color.g /= 255.0f;
    color.b /= 255.0f;
    color.a /= 255.0f;

    for(int n = 0; n < len; n++) {

        char c = text[n];

        stbtt_bakedchar bakedChar = font.charDatas[c];

        // printf("Char: '%c' | BBox: [%d, %d, %d, %d] | Offset: (%.2f, %.2f) | Advance: %.2f\n",
        // (c >= 32 && c <= 126) ? c : '?', // Displayable char or placeholder
        // bakedChar.x0, bakedChar.y0, bakedChar.x1, bakedChar.y1,      // Bitmap pixel coordinates
        // bakedChar.xoff, bakedChar.yoff,                // Vertex offsets
        // bakedChar.xadvance);

        f32 x0 = bakedChar.xoff * scale + (f32)x;
        f32 y0 = bakedChar.yoff * scale + (f32)y;
        f32 x1 = x0 + (bakedChar.x1 - bakedChar.x0) * scale;
        f32 y1 = y0 + (bakedChar.y1 - bakedChar.y0) * scale;
 
        f32 s0 = (f32)bakedChar.x0 / (f32)font.fontAtlasSize; 
        f32 t0 = (f32)bakedChar.y0 / (f32)font.fontAtlasSize;
        f32 s1 = (f32)bakedChar.x1 / (f32)font.fontAtlasSize;
        f32 t1 = (f32)bakedChar.y1 / (f32)font.fontAtlasSize;

        push_vertex(renderer, (UIVertex){x0, y0, s0, t0, color.r, color.g, color.b, color.a});
        push_vertex(renderer, (UIVertex){x1, y0, s1, t0, color.r, color.g, color.b, color.a});
        push_vertex(renderer, (UIVertex){x0, y1, s0, t1, color.r, color.g, color.b, color.a});
        push_vertex(renderer, (UIVertex){x1, y0, s1, t0, color.r, color.g, color.b, color.a});
        push_vertex(renderer, (UIVertex){x0, y1, s0, t1, color.r, color.g, color.b, color.a});
        push_vertex(renderer, (UIVertex){x1, y1, s1, t1, color.r, color.g, color.b, color.a});

        x += bakedChar.xadvance * scale;
    }    

    glUseProgram(renderer->shader);
    glBindVertexArray(renderer->vao);
    u32 projLoc = glGetUniformLocation(renderer->shader, "projection");
    glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)renderer->projection.mat);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font.fontAtlasTexture);
    glUniform1i(glGetUniformLocation(renderer->shader, "fontAtlas"), 0);

    glBindBuffer(GL_ARRAY_BUFFER, renderer->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(UIVertex) * renderer->vertexCount, (f32*)renderer->vertices);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDrawArrays(GL_TRIANGLES, 0, renderer->vertexCount);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);

}

int main(int argc, char *argv[])
{
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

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
    
    glEnable(GL_MULTISAMPLE);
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

    UIRenderer uiRenderer = {0};
    init_ui_renderer(&uiRenderer, SCREEN_WIDTH, SCREEN_HEIGHT);
    load_font("font/agoestoesan.ttf", &uiRenderer.font, 200.0f, 1024);
    // load_font("font/Inconsolata.ttf", &uiRenderer.font, 128.0f, 1024);
    // load_font("font/OCRAEXT.TTF", &uiRenderer.font, 128.0f, 1024);

    char allChars[126 - 33 + 1];
    for(int n = 33; n < 126; n++) {
        allChars[n - 33] = (char)n;
    }
    allChars[126 - 33] = 0;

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

        char *buffer = "000.000\0";
        sprintf(buffer, "%.0f\0",1 / deltaTime);
        // printf("FPS: %.4f\n", 1.0f / deltaTime);

        // render_text(&uiRenderer, buffer, 10, 60);
        render_text(&uiRenderer, "Hello, OpenGL text rendering is working!", 0, 0, RGBA(255, 0, 255, 255), 30.0f);
        render_text(&uiRenderer, "Hello, OpenGL text rendering is working!", 0, 0, RGBA(0, 255, 255, 255), 64.0f);
        render_text(&uiRenderer, "Hello, OpenGL text rendering is working!", 0, 0, RGBA(255, 255, 0, 255), 128.0f);
        // render_text(&uiRenderer, allChars, 0, 0);
        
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

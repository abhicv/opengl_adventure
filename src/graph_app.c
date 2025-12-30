#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "glew.h"
#include "SDL.h"
#include "SDL_opengl.h"

#include "mesh.c"
#include "shader.c"
#include "texture.c"
#include "matrix.c"
#include "vector3.c"

//ui
#include "font.c"
#include "MicroUI.c"
#include "ui_style.h"
#include "render.c"

//to set DPI awareness on windows
#include <shellscalingapi.h>

#define MUI_ORIGIN_ID 2021
MUI ui;
MUI_Input uiInput;

b32 isPerspective = true;
f32 fov = 45;

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

void Render(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawArrays(GL_TRIANGLES, 0, mesh.faceCount * 3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
}

void RenderOutline(Mesh mesh, unsigned int shaderProgram)
{
    glLineWidth(4);
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawArrays(GL_LINES, 0, mesh.faceCount * 3);
    glBindVertexArray(0);
}

f32 F1(f32 x, f32 y)
{
    f32 a = (x*x + y - 11);
    f32 b = (x + y*y - 7);
    return 0.0005 * (a*a + b*b);
}

f32 Function(f32 x, f32 z)
{
    // return sin(x) + cos(z);
    // return 1.5 * sin(((x*x) + (z*z)) / 10);
    // return sqrt(10 - x*x - z*z);
    return F1(x, z);
}

Vector3 CalculateSurfaceNormal(Vector3 v1, Vector3 v2, Vector3 v3)
{
    Vector3 v21 = Vector3Subtract(v2, v1);
    Vector3 v31 = Vector3Subtract(v3, v1);
    Vector3 n = Vector3Cross(v21, v31);
    return Vector3Normalize(n);
}

Vector3 CalculateSmoothNormal(Vector3 v, f32 xStep, f32 zStep)
{
    // 6 trianlgles share same vertex
    Vector3 v1 = {0};
    Vector3 v2 = {0};
    Vector3 v3 = {0};
    
    //triangle 1
    v1 = (Vector3){.x = v.x - xStep, .z = v.z};
    v2 = (Vector3){.x = v.x, .z = v.z - zStep};
    v3 = (Vector3){.x = v.x, .z = v.z};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n1 = CalculateSurfaceNormal(v1, v2, v3);
    
    //triangle 2
    v1 = (Vector3){.x = v.x, .z = v.z};
    v2 = (Vector3){.x = v.x + xStep, .z = v.z - zStep};
    v3 = (Vector3){.x = v.x, .z = v.z - zStep};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n2 = CalculateSurfaceNormal(v1, v2, v3);
    
    //triangle 3
    v1 = (Vector3){.x = v.x, .z = v.z};
    v2 = (Vector3){.x = v.x + xStep, .z = v.z};
    v3 = (Vector3){.x = v.x + xStep, .z = v.z - zStep};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n3 = CalculateSurfaceNormal(v1, v2, v3);
    
    //triangle 4
    v1 = (Vector3){.x = v.x, .z = v.z};
    v2 = (Vector3){.x = v.x, .z = v.z + zStep};
    v3 = (Vector3){.x = v.x + xStep, .z = v.z};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n4 = CalculateSurfaceNormal(v1, v2, v3);
    
    //triangle 5
    v1 = (Vector3){.x = v.x, .z = v.z};
    v2 = (Vector3){.x = v.x - xStep, .z = v.z + zStep};
    v3 = (Vector3){.x = v.x, .z = v.z + zStep};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n5 = CalculateSurfaceNormal(v1, v2, v3);
    
    //triangle 6
    v1 = (Vector3){.x = v.x, .z = v.z};
    v2 = (Vector3){.x = v.x - xStep, .z = v.z};
    v3 = (Vector3){.x = v.x - xStep, .z = v.z + zStep};
    v1.y = Function(v1.x, v1.z);
    v2.y = Function(v2.x, v2.z);
    v3.y = Function(v3.x, v3.z);
    Vector3 n6 = CalculateSurfaceNormal(v1, v2, v3);
    
    Vector3 n = {0};
    n.x = (n1.x + n2.x + n3.x + n4.x + n5.x + n6.x) / 6;
    n.y = (n1.y + n2.y + n3.y + n4.y + n5.y + n6.y) / 6;
    n.z = (n1.z + n2.z + n3.z + n4.z + n5.z + n6.z) / 6;
    
    return Vector3Normalize(n);
}

Mesh GenerateMesh()
{
    f64 xStart = -10.0;
    f64 xEnd = 10.0;
    f64 xRange = abs(xStart - xEnd);
    f64 xStep = 0.1;
    
    f64 zStart = -10.0;
    f64 zEnd = 10.0;
    f64 zRange = abs(zStart - zEnd);
    f64 zStep = 0.1;
    
    f64 f = (xRange * zRange * 2.0) / (zStep * xStep);
    u32 faceCount = (u32)ceil(f);
    
    Vector3 *vertices = (Vector3*)malloc(sizeof(Vector3) * faceCount * 3);
    Vector2 *texCoords = (Vector2*)malloc(sizeof(Vector2) * faceCount * 3);
    Vector3 *normals = (Vector3*)malloc(sizeof(Vector3) * faceCount * 3);
    
    f64 u = 0;
    f64 v = 0;
    f64 uStep = xStep / xRange;
    f64 vStep = zStep / zRange;
    
    u32 vertexCount = 0;
    for(f32 x = xStart; x < xEnd; x += xStep)
    {
        v = 0.0;
        for(f32 z = zStart; z < zEnd; z += zStep)
        {
            vertices[vertexCount] = (Vector3){.x = x, .z = z};
            vertices[vertexCount].y = Function(vertices[vertexCount].x, vertices[vertexCount].z);
            
            vertices[vertexCount + 1] = (Vector3){.x = x + xStep, .z = z};
            vertices[vertexCount + 1].y = Function(vertices[vertexCount + 1].x, vertices[vertexCount + 1].z);
            
            vertices[vertexCount + 2] = (Vector3){.x = x, .z = z + zStep};
            vertices[vertexCount + 2].y = Function(vertices[vertexCount + 2].x, vertices[vertexCount + 2].z);
            
            texCoords[vertexCount] = (Vector2){.x = u, .y = v};
            texCoords[vertexCount + 1] = (Vector2){.x = u + uStep, .y = v};
            texCoords[vertexCount + 2] = (Vector2){.x = u, .y = v + vStep};
            
            /*
            //flat normals
            Vector3 vec1 = Vector3Subtract(vertices[vertexCount + 1], vertices[vertexCount]);
            Vector3 vec2 = Vector3Subtract(vertices[vertexCount + 2], vertices[vertexCount]);
            Vector3 n = Vector3Cross(vec2, vec1);
            n = Vector3Normalize(n);
            normals[vertexCount] = n;
            normals[vertexCount + 1] = n;
            normals[vertexCount + 2] = n;
            */
            
            normals[vertexCount] = CalculateSmoothNormal(vertices[vertexCount], xStep, zStep);
            normals[vertexCount + 1] = CalculateSmoothNormal(vertices[vertexCount + 1], xStep, zStep);
            normals[vertexCount + 2] = CalculateSmoothNormal(vertices[vertexCount + 2], xStep, zStep);
            
            vertexCount += 3;
            
            vertices[vertexCount] = (Vector3){.x = x, .z = z + zStep};
            vertices[vertexCount].y = Function(vertices[vertexCount].x, vertices[vertexCount].z);
            
            vertices[vertexCount + 1] = (Vector3){.x = x + xStep, .z = z};
            vertices[vertexCount + 1].y = Function(vertices[vertexCount + 1].x, vertices[vertexCount + 1].z);
            
            vertices[vertexCount + 2] = (Vector3){.x = x + xStep, .z = z + zStep};
            vertices[vertexCount + 2].y = Function(vertices[vertexCount + 2].x, vertices[vertexCount + 2].z);
            
            texCoords[vertexCount] = (Vector2){.x = u, .y = v + vStep};
            texCoords[vertexCount + 1] = (Vector2){.x = u + uStep, .y = v};
            texCoords[vertexCount + 2] = (Vector2){.x = u + uStep, .y = v + vStep};
            
            /*
            //flat normals
            vec1 = Vector3Subtract(vertices[vertexCount + 1], vertices[vertexCount]);
            vec2 = Vector3Subtract(vertices[vertexCount + 2], vertices[vertexCount]);
            n = Vector3Cross(vec2, vec1);
            n = Vector3Normalize(n);
            normals[vertexCount] = n;
            normals[vertexCount + 1] = n;
            normals[vertexCount + 2] = n;
                                    */
            
            normals[vertexCount] = CalculateSmoothNormal(vertices[vertexCount], xStep, zStep);
            normals[vertexCount + 1] = CalculateSmoothNormal(vertices[vertexCount + 1], xStep, zStep);
            normals[vertexCount + 2] = CalculateSmoothNormal(vertices[vertexCount + 2], xStep, zStep);
            
            vertexCount += 3;
            
            // vertexCount -= 6;
            // vertices[vertexCount].y = 0;
            // vertices[vertexCount + 1].y = 0;
            // vertices[vertexCount + 2].y = 0;
            // vertices[vertexCount + 3].y = 0;
            // vertices[vertexCount + 4].y = 0;
            // vertices[vertexCount + 5].y = 0;
            // vertexCount += 6;
            
            v += vStep;
            
            if(v >= 1.0)
            {
                v = 0;
            }
        }
        
        u += uStep;
        
        if(u >= 1.0)
        {
            u = 0;
        }
    }
    
    printf("vertex_count: %d, tris_count: %d\n", vertexCount, faceCount);
    
    //vertex buffers
    unsigned int vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    
    //vertex position(xyz)
    unsigned int vertexBufferID = 0;
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * faceCount * 3, (float*)vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    
    //texture coordinates(uv)
    unsigned int texCoordBuffer = 0;
    glGenBuffers(1, &texCoordBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, texCoordBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector2) * faceCount * 3, (float*)texCoords, GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
    
    //normals
    unsigned int normalBuffer = 0;
    glGenBuffers(1, &normalBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * faceCount * 3, (float*)normals, GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    free(vertices);
    free(texCoords);
    free(normals);
    
    Mesh mesh = {0};
    mesh.vao = vao;
    mesh.faceCount = faceCount;
    
    return mesh;
}

int main(int argc, char *argv[])
{
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
    
    SDL_Window *window = NULL;
    SDL_GLContext context = {0};
    SDL_Event event = {0};
    
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    
    int result = SDL_Init(SDL_INIT_EVERYTHING);
    
    if (result < 0)
    {
        return 0;
    }

    window = SDL_CreateWindow("Graph App", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);
    
    if (!window)
    {
        return 0;
    }

    context = SDL_GL_CreateContext(window);

    if (!context)
    {
        return 0;
    }

    glewInit();

    SDL_GL_SetSwapInterval(1);
    printf("OpenGL version supported by this platform (%s): \n", glGetString(GL_VERSION));
    
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    Mesh mesh = GenerateMesh();
    unsigned int texture = CreateTexture("assets/uvgrid.png");
    unsigned int shader = CreateShaderProgram("shaders/graph.vert", "shaders/graph.frag");
    unsigned int shaderOutline = CreateShaderProgram("shaders/unlit.vert", "shaders/unlit.frag");
    
    //camera
    Vector3 camPosition = {0.0f, 0.0f, 0.0f};
    Vector3 camForward = {0.0f, 0.0f, -1.0f};
    Vector3 camUp = {0.0f, 1.0f, 0.0f};
    f32 camTheta = 0;
    f32 camPhi = 3.14 / 4;
    
    //ui frame rect
    Rect panel;
    panel.x = 0;
    panel.y = 0;
    panel.width = SCREEN_WIDTH * 0.2;
    panel.height = SCREEN_HEIGHT;
    
    Buffer uiBuffer = {0};
    uiBuffer.data = (u32*)malloc(sizeof(u32) * panel.width * panel.height);
    uiBuffer.width = panel.width;
    uiBuffer.height = panel.height;
    
    FontData *fontData = LoadFont("font/Inconsolata.ttf", 22.0f);
    
    //ui texture
    unsigned int uiTexture;
    glGenTextures(1, &uiTexture);
    glBindTexture(GL_TEXTURE_2D, uiTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    Vector3 vertices[4] = {
        [0] = {panel.x, panel.y, 0},
        [1] = {panel.x + panel.width, panel.y, 0},
        [2] = {panel.x + panel.width, panel.y + panel.height, 0},
        [3] = {panel.x, panel.y + panel.height, 0},
    };
    
    Vector2 texCoords[4] = {
        [0] = {0, 0},
        [1] = {1, 0},
        [2] = {1, 1},
        [3] = {0, 1},
    };
    
    unsigned int indicies[6] = {
        0, 1, 2,
        0, 2, 3
    };
    
    unsigned int vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    
    //vertex position(xyz)
    unsigned int vertexBufferID = 0;
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * 4, (float*)vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    
    //texture coordinates(uv)
    unsigned int texCoordBuffer = 0;
    glGenBuffers(1, &texCoordBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, texCoordBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector2) * 4, (float*)texCoords, GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
    
    //vertex indicies
    unsigned int elementBuffer = 0;
    glGenBuffers(1, &elementBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), indicies, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    unsigned int uiShader = CreateShaderProgram("shaders/ui.vert", "shaders/ui.frag");
    
    Matrix4x4 uiProjection =  CreateOrthoProjectionMatrix(SCREEN_WIDTH, 0, SCREEN_HEIGHT, 0, 0, 1);
    unsigned int uiProjLoc = glGetUniformLocation(uiShader, "projection");
    glUseProgram(uiShader);
    glUniformMatrix4fv(uiProjLoc, 1, GL_TRUE, (GLfloat*)uiProjection.mat);
    
    f32 xtheta = 0.0f;
    f32 ytheta = 0.0f;
    f32 ztheta = 0.0f;
    f32 zoom = 10.0;
    
    //performance counters
    u64 performanceFreq = SDL_GetPerformanceFrequency();
    f32 deltaTime = 0.016f;
    f32 time = 0;
    
    b32 running = true;
    while(running)
    {
        u64 startTime = SDL_GetPerformanceCounter();
        time += deltaTime;
        
        uiInput.backSpaceDown = false;
        uiInput.bTextInput = false;
        
        while(SDL_PollEvent(&event))
        {
            MUI_GetInput(&uiInput, &event);
            
            if(event.type == SDL_QUIT)
            {
                running = false;
            }
            else if(event.type == SDL_MOUSEWHEEL)
            {
                if(event.wheel.y < 0)
                {
                    zoom *= 1.05f;
                }
                else if(event.wheel.y > 0)
                {
                    zoom /= 1.05f;
                }
            }
            else if(event.type == SDL_KEYDOWN)
            {
                if(event.key.keysym.sym == SDLK_ESCAPE)
                {
                    running = false;
                }
            }
            else if(event.type == SDL_MOUSEMOTION)
            {
                if(event.motion.state & SDL_BUTTON_RMASK)
                {
                    camTheta += event.motion.xrel * deltaTime / 5;
                    
                    f32 phi = camPhi + event.motion.yrel * deltaTime / 5;
                    if(phi >= -3.14 / 4 && phi <= 3.14 / 4)
                    {
                        camPhi += event.motion.yrel * deltaTime / 5;
                    }
                }
            }
        }
        
        camPosition.x = zoom * cos(camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.z = zoom * sin(camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.y = zoom * cos((3.14159f / 2.0f) - camPhi);
        
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        Matrix4x4 translate = Translate(0.0f, 0.0f, 0.0f);
        Matrix4x4 rotate = Rotate(xtheta, ytheta, ztheta);
        Matrix4x4 model = Matrix4x4Multiply(translate, rotate);
        
        unsigned int modelLoc = glGetUniformLocation(shader, "model");
        glUseProgram(shader);
        glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (GLfloat*)model.mat);
        
        modelLoc = glGetUniformLocation(shaderOutline, "model");
        glUseProgram(shaderOutline);
        glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (GLfloat*)model.mat);
        
        Matrix4x4 view = LookAt(camPosition, (Vector3){0, 0, 0}, camUp);
        unsigned int viewLoc = glGetUniformLocation(shader, "view");
        glUseProgram(shader);
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (GLfloat*)view.mat);
        
        viewLoc = glGetUniformLocation(shaderOutline, "view");
        glUseProgram(shaderOutline);
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (GLfloat*)view.mat);
        
        Matrix4x4 projection = {0};
        if(isPerspective)
        {
            projection = CreatePrespectiveProjectionMatrix((f32)SCREEN_WIDTH / (f32)SCREEN_HEIGHT, fov, 0.1f, 500.0f);
        }
        else
        {
            f32 r = zoom * SCREEN_WIDTH / SCREEN_HEIGHT;
            projection = CreateOrthoProjectionMatrix(r, -r, -zoom, zoom, -10.0f, 500.0f);
        }
        
        unsigned int projLoc = glGetUniformLocation(shader, "projection");
        glUseProgram(shader);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (GLfloat*)projection.mat);
        
        projLoc = glGetUniformLocation(shaderOutline, "projection");
        glUseProgram(shaderOutline);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (GLfloat*)projection.mat);
        
        Render(mesh, shader, texture);
        RenderOutline(mesh, shaderOutline);
        
        //Rendering UI
#if 1
        ClearBuffer(&uiBuffer, (Color){20, 20, 20, 220});
        MUI_BeginFrame(&ui, &uiInput);
        
        MUI_Rect rect = {0};
        rect.x = 10;
        rect.y = 10;
        rect.width = panel.width - (2*10);
        rect.height = 30;
        
        MUI_PushColumnLayout(&ui, rect, 5);
        {
            if(MUI_ButtonA(&ui, GEN_MUI_ID(), "reset rotations", buttonStyle))
            {
                xtheta = 0.0f;
                ytheta = 0.0f;
                ztheta = 0.0f;
            }
            
            char *str = isPerspective ? "prespective" : "orthographic";
            
            if(MUI_ButtonA(&ui, GEN_MUI_ID(), str, buttonStyle))
            {
                isPerspective = !isPerspective;
            }
            
            MUI_TextA(&ui, GEN_MUI_ID(), "x-axis:", 20, textStyle);
            xtheta = MUI_SliderA(&ui, GEN_MUI_ID(), xtheta/360.0f, sliderStyle);
            
            MUI_TextA(&ui, GEN_MUI_ID(), "y-axis:", 20, textStyle);
            ytheta = MUI_SliderA(&ui, GEN_MUI_ID(), ytheta/360.0f, sliderStyle);
            
            MUI_TextA(&ui, GEN_MUI_ID(), "z-axis;", 20, textStyle);
            ztheta = MUI_SliderA(&ui, GEN_MUI_ID(), ztheta/360.0f, sliderStyle);
            
            char buf[50] = {0};
            sprintf(buf, "field of view: %0.1f deg", fov);
            MUI_TextA(&ui, GEN_MUI_ID(), buf, 20, textStyle);
            fov = MUI_SliderA(&ui, GEN_MUI_ID(), fov/90.0f, sliderStyle);
            fov *= 90.0f;
            
            xtheta *= 360.0f;
            ytheta *= 360.0f;
            ztheta *= 360.0f;
            
            char fpsStr[50] = {0};
            sprintf(fpsStr, "%0.0f FPS", 1/deltaTime);
            MUI_TextA(&ui, GEN_MUI_ID(), fpsStr, 20, textStyle);
        }
        
        MUI_PopLayout(&ui);
        
        MUI_EndFrame(&ui, &uiBuffer, fontData);
        
        //setting up opengl texture from ui buffer
        glBindTexture(GL_TEXTURE_2D, uiTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, uiBuffer.width, uiBuffer.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, (char*)uiBuffer.data);
        
        glUseProgram(uiShader);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindVertexArray(0);
        
#endif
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


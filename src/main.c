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

TextEdit textEdit;
b32 isPerspective = true;
b32 isWireFrame = false;
f32 fov = 45;

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

void Render(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawElements(GL_TRIANGLES, mesh.faceCount * 3, GL_UNSIGNED_INT, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
}

void Render_2(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    
    if(isWireFrame)
    {
        glDrawArrays(GL_LINES, 0, mesh.faceCount * 3);
    }
    else
    {
        glDrawArrays(GL_TRIANGLES, 0, mesh.faceCount * 3);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Render_3(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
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
    
    SDL_Window *window = SDL_CreateWindow("OpenGL Demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);
    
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
    
    // Mesh mesh = LoadObjToVAO_2("assets/teapot.obj");
    // Mesh mesh = LoadObjToVAO_2("assets/cube_2.obj");
    // Mesh mesh = LoadObjToVAO_2("assets/aircraft.obj");
    // Mesh mesh = LoadObjToVAO("assets/aircraft.obj");
    // Mesh mesh = LoadObjToVAO("assets/arena.obj");
    Mesh lightMesh = LoadObjToVAO("assets/cube.obj");

    // Mesh mesh = load_obj("assets/aircraft.obj");
    // Mesh mesh = load_obj_fast("assets/aircraft.obj");
    // Mesh mesh = load_obj_fast("assets/teapot.obj");
    // Mesh mesh = load_obj("assets/teapot.obj");
    Mesh mesh = load_obj("assets/monkey.obj");
    
    // unsigned int texture = CreateTexture("assets/House_Albedo.png");
    unsigned int texture = CreateTexture("assets/uvgrid.png");
    // unsigned int texture = CreateTexture("assets/colorgrid.png");
    unsigned int shader = CreateShaderProgram("shaders/simple_lit.vert", "shaders/toon_lit.frag");
    unsigned int shaderUnlit = CreateShaderProgram("shaders/unlit.vert", "shaders/unlit.frag");
    
    //camera
    Vector3 camPosition = {0.0f, 0.0f, 0.0f};
    Vector3 camForward = {0.0f, 0.0f, -1.0f};
    Vector3 camUp = {0.0f, 1.0f, 0.0f};
    f32 camTheta = 0;
    f32 camPhi = 3.14 / 4;
    
    //user interface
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
    unsigned long long int startTime = 0;
    unsigned long long int endTime = 0;
    unsigned long long int performanceFreq = SDL_GetPerformanceFrequency();
    float deltaTime = 0.016f;
    float time = 0;
    
    bool running = true;
    SDL_Event event = {0};
    
    while(running)
    {
        startTime = SDL_GetPerformanceCounter();
        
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
        
        Matrix4x4 view = LookAt(camPosition, (Vector3){0, 0, 0}, camUp);
        unsigned int viewLoc = glGetUniformLocation(shader, "view");
        glUseProgram(shader);
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (GLfloat*)view.mat);
        
        viewLoc = glGetUniformLocation(shaderUnlit, "view");
        glUseProgram(shaderUnlit);
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (GLfloat*)view.mat);
        
        Matrix4x4 projection = {0};
        if(isPerspective)
        {
            projection = CreatePrespectiveProjectionMatrix((f32)SCREEN_WIDTH / (f32)SCREEN_HEIGHT, fov, 0.1f, 300.0f);
        }
        else
        {
            f32 r = zoom * SCREEN_WIDTH / SCREEN_HEIGHT;
            projection = CreateOrthoProjectionMatrix(r, -r, -zoom, zoom, -10.0f, 100.0f);
        }
        
        unsigned int projLoc = glGetUniformLocation(shader, "projection");
        glUseProgram(shader);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (GLfloat*)projection.mat);
        
        projLoc = glGetUniformLocation(shaderUnlit, "projection");
        glUseProgram(shaderUnlit);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (GLfloat*)projection.mat);
        
        unsigned int lightPosLoc = glGetUniformLocation(shader, "lightPos");
        glUseProgram(shader);
        f32 lightPos[3] = {5.0f, 5.0f, 5.0f};
        glUniform3fv(lightPosLoc, 1, &lightPos[0]);
        
        // Render_2(mesh, shader, texture);
        // Render(mesh, shader, texture);
        Render_3(mesh, shader, texture);
        
        int size = 3;
        int space = 6;
        
#if 0
        for(int y = -size; y < size; y++)
        {
            for(int z = -size; z < size; z++)
            {
                for(int x = -size; x < size; x++)
                {
                    translate = Translate(space*x, space*y, space*z);
                    rotate = Rotate(xtheta, ytheta, ztheta);
                    model = Matrix4x4Multiply(translate, rotate);
                    glUseProgram(shader);
                    glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (GLfloat*)model.mat);
                    Render_2(mesh, shader, texture);
                }
            }
        }
        
#endif
        //light mesh
        translate = Translate(lightPos[0], lightPos[1], lightPos[2]);
        Matrix4x4 scale = Scale(0.2, 0.2, 0.2);
        model = Matrix4x4Multiply(translate, scale);
        
        modelLoc = glGetUniformLocation(shaderUnlit, "model");
        glUseProgram(shaderUnlit);
        glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (GLfloat*)model.mat);
        Render(lightMesh, shaderUnlit, texture);
        
#if 1
        //Rendering UI
        ClearBuffer(&uiBuffer, (Color){20, 20, 20, 220});
        MUI_BeginFrame(&ui, &uiInput);
        
        MUI_Rect rect;
        rect.x = 10;
        rect.y = 10;
        rect.width = panel.width - (2*10);
        rect.height = 30;
        
        MUI_PushColumnLayout(&ui, rect, 5);
        {
            if(MUI_ButtonA(&ui, GEN_MUI_ID(), "reset rotations\0", buttonStyle))
            {
                xtheta = 0.0f;
                ytheta = 0.0f;
                ztheta = 0.0f;
            }
            
            char *str = 0;
            
            if(isPerspective)
            {
                str = "orthographic\0";
            }
            else
            {
                str = "prespective\0";
            }
            
            if(MUI_ButtonA(&ui, GEN_MUI_ID(), str, buttonStyle))
            {
                isPerspective = !isPerspective;
            }
            
            char *w = 0;
            if(isWireFrame)
            {
                w = "filled\0";
            }
            else
            {
                w = "wireframe\0";
            }
            
            if(MUI_ButtonA(&ui, GEN_MUI_ID(), w, buttonStyle))
            {
                isWireFrame = !isWireFrame;
            }
            
            MUI_TextA(&ui, GEN_MUI_ID(), "x-axis:", 20, textStyle);
            xtheta = MUI_SliderA(&ui, GEN_MUI_ID(), xtheta/360.0f, sliderStyle);
            
            MUI_TextA(&ui, GEN_MUI_ID(), "y-axis:", 20, textStyle);
            ytheta = MUI_SliderA(&ui, GEN_MUI_ID(), ytheta/360.0f, sliderStyle);
            
            MUI_TextA(&ui, GEN_MUI_ID(), "z-axis;", 20, textStyle);
            ztheta = MUI_SliderA(&ui, GEN_MUI_ID(), ztheta/360.0f, sliderStyle);
            
            char s[50];
            sprintf(s, "field of view: %0.1f deg\0", fov);
            MUI_TextA(&ui, GEN_MUI_ID(), s, 20, textStyle);
            fov = MUI_SliderA(&ui, GEN_MUI_ID(), fov/90.0f, sliderStyle);
            fov *= 90.0f;
            
            xtheta *= 360.0f;
            ytheta *= 360.0f;
            ztheta *= 360.0f;
            
            char fpsStr[50];
            sprintf(fpsStr, "FPS: %0.2f\0", 1/deltaTime);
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
        
        endTime = SDL_GetPerformanceCounter();
        unsigned long long int elapsed = (endTime - startTime) * 1000 / performanceFreq;
        deltaTime = (float)elapsed / 1000.0f;
    }
    
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    
    SDL_Quit();
    
    return 0;
}


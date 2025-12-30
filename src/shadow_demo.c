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

#include "opengl_renderer.c"
#include "entity.c"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../STB/stb_image_write.h"

// to set DPI awareness on windows
#include <shellscalingapi.h>

b32 isPerspective = true;
b32 isWireFrame = false;
f32 fov = 45;

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

void save_depthmap_to_png(u32 shadowFBO) {

    u32 width = SHADOW_MAP_SIZE;
    u32 height = SHADOW_MAP_SIZE;

    float *depthPixels = (float *)malloc(SHADOW_MAP_SIZE * SHADOW_MAP_SIZE * sizeof(float));
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glReadPixels(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, GL_DEPTH_COMPONENT, GL_FLOAT, depthPixels);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    unsigned char *bytePixels = (unsigned char *)malloc(width * height);

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            float depth = depthPixels[y * width + x];
            bytePixels[(height - 1 - y) * width + x] = (unsigned char)(depth * 255.0f);
        }
    }

    stbi_write_png("depth.png", width, height, 1, bytePixels, width);

    printf("saved depthmap to depth.png\n");

    free(depthPixels);
    free(bytePixels);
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

    SDL_Window *window = SDL_CreateWindow("Game Demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);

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

    Mesh teapotMesh = load_obj("assets/teapot_small.obj");
    Mesh monkeyMesh = load_obj("assets/monkey.obj");
    Mesh planeMesh = create_plane();
    Mesh lightMesh = load_obj("assets/cube.obj");

    // Mesh mesh = load_obj("assets/monkey_high.obj");
    // Mesh mesh = load_obj("assets/monkey.obj");
    // Mesh mesh = load_obj("assets/generator.obj");

    u32 texture = CreateTexture("assets/uvgrid.png");
    u32 shader = CreateShaderProgram("shaders/simple_lit_shadow.vert", "shaders/simple_lit_shadow.frag");
    // u32 shader = CreateShaderProgram("shaders/simple_lit.vert", "shaders/toon_lit.frag");
    u32 shadowShader = CreateShaderProgram("shaders/unlit.vert", "shaders/unlit.frag");
    // u32 shader = CreateShaderProgram("shaders/simple_lit.vert", "shaders/toon_outline_lit.frag");
    u32 shaderUnlit = CreateShaderProgram("shaders/unlit.vert", "shaders/unlit.frag");

    Entity planeEntity = {0};
    planeEntity.mesh = planeMesh;
    planeEntity.shaderProgram = shader;
    planeEntity.texture = texture;
    planeEntity.position = (Vector3){0, 0, 0};
    planeEntity.rotation = (Vector3){0, 0, 0};
    planeEntity.scale = (Vector3){100.0f, 100.0f, 1.0f};

    Entity teapotEntity = {0};
    teapotEntity.mesh = teapotMesh;
    teapotEntity.shaderProgram = shader;
    teapotEntity.texture = texture;
    teapotEntity.position = (Vector3){0, 0, 0};
    teapotEntity.rotation = (Vector3){0, 0, 0};
    teapotEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity monkeyEntity = {0};
    monkeyEntity.mesh = monkeyMesh;
    monkeyEntity.shaderProgram = shader;
    monkeyEntity.texture = texture;
    monkeyEntity.position = (Vector3){0, 0.5, 0.4};
    monkeyEntity.rotation = (Vector3){90, 0, 0};
    monkeyEntity.scale = (Vector3){0.2f, 0.2f, 0.2f};
    // monkeyEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity entities[] = {planeEntity, teapotEntity, monkeyEntity};

    u32 entityCount = sizeof(entities) / sizeof(Entity);
    printf("entity count: %d\n", entityCount);

    f32 lightPos[3] = {0.0f, 1.0f, 1.0f};

    // camera
    // Vector3 camPosition = {0.0f, 0.0f, 0.0f};
    Vector3 camPosition = {1.0f, 1.0f, 1.0f};
    Vector3 camUp = {0.0f, 0.0f, 1.0f};

    f32 camTheta = 3.14 / 4;
    f32 camPhi = 3.14 / 4;

    f32 pitch = 0.0f;
    f32 yaw = 0.0f;

    f32 xtheta = 0.0f;
    f32 ytheta = 0.0f;
    f32 ztheta = 0.0f;

    f32 zoom = 2.0;

    // performance counters
    u64 startTime = 0;
    u64 endTime = 0;
    u64 performanceFreq = SDL_GetPerformanceFrequency();

    f32 deltaTime = 0.016f;
    f32 time = 0;

    bool running = true;
    SDL_Event event = {0};

    SDL_SetRelativeMouseMode(SDL_TRUE);

    u32 shadowFBO;
    glGenFramebuffers(1, &shadowFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);

    u32 shadowMap;
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    f32 borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(
        GL_FRAMEBUFFER,      // Target
        GL_DEPTH_ATTACHMENT, // The "socket" on the FBO
        GL_TEXTURE_2D,       // Texture type
        shadowMap,           // The texture ID to plug in
        0                    // Mipmap level (usually 0)
    );
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // f32 shadowPassZoom = 1.0f;
    // f32 r = shadowPassZoom * SHADOW_MAP_SIZE / SHADOW_MAP_SIZE;
    f32 size = 1.0f;
    Matrix4x4 shadowPassProjection = CreateOrthoProjectionMatrix(size, -size, -size, size, 0.1f, 100.0f);

    f32 angle = 0.0f;
    while (running)
    {
        startTime = SDL_GetPerformanceCounter();

        time += deltaTime;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
            else if (event.type == SDL_MOUSEWHEEL)
            {
                if (event.wheel.y < 0)
                {
                    zoom *= 1.05f;
                }
                else if (event.wheel.y > 0)
                {
                    zoom /= 1.05f;
                }
            }
            else if (event.type == SDL_KEYUP) 
            {
                if (event.key.keysym.sym == SDLK_v)
                {
                    save_depthmap_to_png(shadowFBO);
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

                    f32 speed = 15.0f * deltaTime; // Adjust 5.0f to change speed

                    f32 p = DEG2RAD(pitch);
                    f32 y = DEG2RAD(yaw);

                    // This is your 'Forward' vector (the inverse of your zaxis)
                    Vector3 forward = {
                        -sinf(y) * cosf(p),
                        sinf(p),
                        -cosf(y) * cosf(p)};

                    // This is your 'Right' vector (your xaxis)
                    Vector3 right = {
                        cosf(y),
                        0.0f,
                        -sinf(y)};

                    if (event.key.keysym.sym == SDLK_w)
                        camPosition = Vector3Add(camPosition, Vector3ScalarMul(forward, speed));
                    if (event.key.keysym.sym == SDLK_s)
                        camPosition = Vector3Subtract(camPosition, Vector3ScalarMul(forward, speed));
                    if (event.key.keysym.sym == SDLK_d)
                        camPosition = Vector3Add(camPosition, Vector3ScalarMul(right, speed));
                    if (event.key.keysym.sym == SDLK_a)
                        camPosition = Vector3Subtract(camPosition, Vector3ScalarMul(right, speed));
                }
            }
            else if (event.type == SDL_MOUSEMOTION)
            {
                if (event.motion.state & SDL_BUTTON_RMASK)
                {
                    camTheta += event.motion.xrel * deltaTime / 5;

                    f32 phi = camPhi + event.motion.yrel * deltaTime / 5;
                    if (phi >= -3.14 / 4 && phi <= 3.14 / 4)
                    {
                        camPhi += event.motion.yrel * deltaTime / 5;
                    }
                }

                pitch += -event.motion.yrel * deltaTime * 5;
                yaw += -event.motion.xrel * deltaTime * 5;
            }
        }

        camPosition.x = zoom * cos(camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.y = zoom * sin(-camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.z = zoom * cos((3.14159f / 2.0f) - camPhi);

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Matrix4x4 view = LookAt(camPosition, (Vector3){0, 0, 0}, camUp);
        // Matrix4x4 view = FPSView(camPosition, pitch, yaw);

        Matrix4x4 projection = {0};
        if (isPerspective)
        {
            projection = CreatePrespectiveProjectionMatrix((f32)SCREEN_WIDTH / (f32)SCREEN_HEIGHT, fov, 0.1f, 300.0f);
        }
        else
        {
            f32 r = zoom * SCREEN_WIDTH / SCREEN_HEIGHT;
            projection = CreateOrthoProjectionMatrix(r, -r, -zoom, zoom, -10.0f, 100.0f);
        }

        Matrix4x4 shadowPassView = LookAt((Vector3){lightPos[0], lightPos[1], lightPos[2]}, (Vector3){0, 0, 0}, (Vector3){0, 0, 1});
        shadow_pass(entities, entityCount,  shadowFBO, shadowShader, shadowPassProjection, shadowPassView, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        unsigned int modelLoc = glGetUniformLocation(shader, "model");
        unsigned int viewLoc = glGetUniformLocation(shader, "view");
        unsigned int projLoc = glGetUniformLocation(shader, "projection");
        unsigned int shadowViewLoc = glGetUniformLocation(shader, "lightView");
        unsigned int shadowProjLoc = glGetUniformLocation(shader, "lightProjection");
        u32 lightPosLoc = glGetUniformLocation(shader, "lightPos");
        u32 lightDirLoc = glGetUniformLocation(shader, "lightDir");
        u32 viewPos = glGetUniformLocation(shader, "viewPos");

        for (int i = 0; i < entityCount; i++)
        {
            Matrix4x4 scale = Scale(entities[i].scale.x, entities[i].scale.y, entities[i].scale.z);
            Matrix4x4 rotate = Rotate(entities[i].rotation.x, entities[i].rotation.y, entities[i].rotation.z);
            Matrix4x4 translate = Translate(entities[i].position.x, entities[i].position.y, entities[i].position.z);
            Matrix4x4 model = Matrix4x4Multiply(translate, Matrix4x4Multiply(rotate, scale));
            
            glUseProgram(entities[i].shaderProgram);
            
            glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (f32 *)model.mat);

            glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);

            glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);

            glUniformMatrix4fv(shadowViewLoc, 1, GL_TRUE, (f32 *)shadowPassView.mat);

            glUniformMatrix4fv(shadowProjLoc, 1, GL_TRUE, (f32 *)shadowPassProjection.mat);

            glUniform3fv(lightPosLoc, 1, &lightPos[0]);

            glUniform3fv(lightDirLoc, 1, (f32*)&(Vector3){.x = -lightPos[0], .y = -lightPos[1], .z = -lightPos[2]});

            glUniform3fv(viewPos, 1, (f32 *)&camPosition);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, entities[i].texture);
            glUniform1i(glGetUniformLocation(entities[i].shaderProgram, "textureData"), 0);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, shadowMap);
            glUniform1i(glGetUniformLocation(entities[i].shaderProgram, "shadowMap"), 1);

            Render(entities[i].mesh, entities[i].shaderProgram, entities[i].texture);
        }

        {
            angle += (1.0f * deltaTime);

            // f32 theta = time * 0.7f + sinf(time * 0.3f) * 2.0f;
            // f32 phi = time * 0.5f + cosf(time * 0.4f) * 1.5f;

            // lightPos[0] = 1.0f * cos(theta) * sin(phi);
            // lightPos[1] = 1.0f * -sin(phi) * cos(theta);
            // lightPos[2] = 1.0f;

            lightPos[0] = cos(angle) + sin(angle);
            lightPos[1] = -sin(angle) + cos(angle);
            lightPos[2] = 1.0f;

            // lightPos[2] = 1.0f * cos((3.14159f / 2.0f) - phi);

            // lightPos[0] = 5.0f * cos(angle) * sin((3.14159f / 2.0f) - angle);
            // lightPos[1] = 5.0f * sin(angle) * sin((3.14159f / 2.0f) - angle);
            // lightPos[2] = 5.0f * cos((3.14159f / 2.0f) - angle);

            glUseProgram(shaderUnlit);

            u32 viewLoc = glGetUniformLocation(shaderUnlit, "view");
            glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);

            u32 projLoc = glGetUniformLocation(shaderUnlit, "projection");
            glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);

            Matrix4x4 translate = Translate(lightPos[0], lightPos[1], lightPos[2]);
            Matrix4x4 scale = Scale(0.05, 0.05, 0.05);
            Matrix4x4 model = Matrix4x4Multiply(translate, scale);

            u32 modelLoc = glGetUniformLocation(shaderUnlit, "model");
            glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (f32 *)model.mat);

            Render(lightMesh, shaderUnlit, texture);
        }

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

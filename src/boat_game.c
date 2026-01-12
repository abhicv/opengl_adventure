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

// to set DPI awareness on windows
#include <shellscalingapi.h>

b32 isNoShaderMode = false;
f32 fov = 60;

#define SCREEN_WIDTH 1600
#define SCREEN_HEIGHT 900

f32 get_wave_height(f32 x, f32 y, f32 time) {
    f32 wave = sin(y * 8.0 + time) * 0.05;
    wave += cos(x * 10.0 + time * 1.5) * 0.05;
    return wave;
}

float lerp(float a, float b, float t) {
    // Ensure t stays between 0 and 1
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    
    return a + t * (b - a);
}

void calculate_frustam_corners_world_space(Matrix4x4 proj, Matrix4x4 view, Vector4 corners[8]) {

    Matrix4x4 PV = Matrix4x4Multiply(proj, view);
    Matrix4x4 invVP = Matrix4x4Inverse(PV);
    
    int i = 0;
    for (int x = 0; x < 2; x++) {
        for (int y = 0; y < 2; y++) {
            for (int z = 0; z < 2; z++) {
                Vector4 pt = {
                    x == 0 ? -1.0f : 1.0f,
                    y == 0 ? -1.0f : 1.0f,
                    z == 0 ? -1.0f : 1.0f,
                    1.0f
                };
                Vector4 worldPt = Matrix4x4MultiplyVector4(invVP, pt);
                worldPt.x = worldPt.x / worldPt.w;
                worldPt.y = worldPt.y / worldPt.w;
                worldPt.z = worldPt.z / worldPt.w;
                corners[i] = worldPt;
                i++;
            }
        }
    }
}

void draw_debug_frustum(Vector4* corners, u32 debugShader) {

    GLuint vbo, vao, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    // Upload the 8 corner positions (xyz only)
    float vertices[24];
    for(int i=0; i<8; i++) {
        vertices[i*3 + 0] = corners[i].x;
        vertices[i*3 + 1] = corners[i].y;
        vertices[i*3 + 2] = corners[i].z;
    }

    unsigned int frustumIndices[] = {
        // Near Plane
        0, 1, 1, 3, 3, 2, 2, 0,
        // Far Plane
        4, 5, 5, 7, 7, 6, 6, 4,
        // Connecting Near to Far
        0, 4, 1, 5, 2, 6, 3, 7
    };

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(frustumIndices), frustumIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Use a simple shader that outputs a solid color (e.g., Bright Green)
    glUseProgram(debugShader); 
    glLineWidth(2.0f);
    glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);

    // Cleanup (or keep buffers and just update data for performance)
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);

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

    SDL_Window *window = SDL_CreateWindow("Paper Boat Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_OPENGL);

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

    Mesh boatMesh = load_obj("assets/paper_boat.obj");
    Mesh skyBoxMesh = create_cube(10000.0);
    Mesh waterMesh = create_grid(100, 100);
    Mesh lightMesh = load_obj("assets/cube.obj");
    Mesh terrainMesh = generate_terrain(200, 100, 10);

    u32 texture = load_texture("assets/uvgrid.png");
    u32 papertexture = load_texture("assets/paper_texture.jpg");
    u32 cubeMap = load_cubemap();

    u32 boatShader = load_shader("shaders/simple_lit_shadow.vert", "shaders/simple_lit_shadow.frag");
    u32 waterShader = load_shader("shaders/water.vert", "shaders/water.frag");
    u32 shadowShader = load_shader("shaders/unlit.vert", "shaders/unlit.frag");
    u32 shaderUnlit = load_shader("shaders/unlit.vert", "shaders/unlit.frag");
    // u32 cubeMapShader = load_shader("shaders/cubemap.vert", "shaders/cubemap.frag");
    u32 cubeMapShader = load_shader("shaders/skybox.vert", "shaders/skybox.frag");
    u32 terrainShader = load_shader("shaders/terrain.vert", "shaders/terrain.frag");
    u32 debugShader = load_shader("shaders/debug.vert", "shaders/debug.frag");

    Entity waterEntity = {0};
    waterEntity.mesh = waterMesh;
    waterEntity.shaderProgram = waterShader;
    waterEntity.texture = texture;
    waterEntity.position = (Vector3){0, 0, 0};
    waterEntity.rotation = (Vector3){0, 0, 0};
    waterEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity boatEntity = {0};
    boatEntity.mesh = boatMesh;
    boatEntity.shaderProgram = boatShader;
    boatEntity.texture = papertexture;
    boatEntity.position = (Vector3){0, 0, 0};
    boatEntity.rotation = (Vector3){0, 0, 0};
    boatEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity cubeMapEntity = {0};
    cubeMapEntity.mesh = skyBoxMesh;
    cubeMapEntity.shaderProgram = cubeMapShader;
    cubeMapEntity.texture = 0;
    cubeMapEntity.position = (Vector3){0, 0, 0};
    cubeMapEntity.rotation = (Vector3){0, 0, 0};
    cubeMapEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity terrainEntity = {0};
    terrainEntity.mesh = terrainMesh;
    terrainEntity.shaderProgram = terrainShader;
    terrainEntity.texture = texture;
    terrainEntity.position = (Vector3){0, 0, 0};
    terrainEntity.rotation = (Vector3){0, 0, 0};
    terrainEntity.scale = (Vector3){1.0f, 1.0f, 1.0f};

    Entity entities[] = {waterEntity, boatEntity, cubeMapEntity, terrainEntity};
    // Entity entities[] = {waterEntity, boatEntity, cubeMapEntity};

    u32 entityCount = sizeof(entities) / sizeof(Entity);
    printf("Entity Count: %d\n", entityCount);

    u32 shadowFBO = 0;
    u32 shadowMap = 0;
    create_shadow_framebuffer_and_map(&shadowFBO, &shadowMap);

    u32 reflectionFBO = 0;
    u32 reflectionMap = 0;
    create_reflection_framebuffer_and_texture(&reflectionFBO, &reflectionMap, SCREEN_WIDTH, SCREEN_HEIGHT);

    // camera
    // Vector3 camPosition = {0.0f, 0.0f, 0.0f};
    Vector3 camPosition = {1.0f, 0.0f, 0.0f};
    Vector3 camUp = {0.0f, 0.0f, 1.0f};

    f32 camTheta = 3.14 / 4;
    f32 camPhi = 3.14 / 4;

    f32 zoom = 5.0;

    u64 startTime = 0;
    u64 endTime = 0;
    u64 performanceFreq = SDL_GetPerformanceFrequency();

    f32 deltaTime = 0.016f;
    f32 time = 0;

    b32 running = true;
    SDL_Event event = {0};

    // SDL_SetRelativeMouseMode(SDL_TRUE);

    f32 lightPos[3] = {0.0f, 1.0f, 0.1f};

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
            else if(event.type == SDL_KEYUP) {
                if (event.key.keysym.sym == SDLK_TAB) {
                    isNoShaderMode = !isNoShaderMode;
                }
                else if (event.key.keysym.sym == SDLK_v)
                {
                    save_depthmap_to_png(shadowFBO, SHADOW_MAP_SIZE); 
                    save_reflection_to_png(reflectionFBO, SCREEN_WIDTH, SCREEN_HEIGHT); 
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
                    // printf("key pressed: %d\n", event.key.keysym.sym);

                    f32 speed = 4.0f * deltaTime; // Adjust 5.0f to change speed

                    Vector3 forward = {1, 0, 0};
                    Vector3 right = {0, -1, 0};

                    Vector3 *position = &entities[1].position;
                    if (event.key.keysym.sym == SDLK_w)
                        *position = Vector3Add(*position, Vector3ScalarMul(forward, speed));
                    if (event.key.keysym.sym == SDLK_s)
                        *position = Vector3Subtract(*position, Vector3ScalarMul(forward, speed));
                    if (event.key.keysym.sym == SDLK_d)
                        *position = Vector3Add(*position, Vector3ScalarMul(right, speed));
                    if (event.key.keysym.sym == SDLK_a)
                        *position = Vector3Subtract(*position, Vector3ScalarMul(right, speed));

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
            }
        }

        glClearColor(0.7f, 0.7f, 0.7f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        camPosition.x = zoom * cos(camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.y = zoom * sin(-camTheta) * sin((3.14159f / 2.0f) - camPhi);
        camPosition.z = zoom * cos((3.14159f / 2.0f) - camPhi);

        camPosition.x += entities[1].position.x;
        camPosition.y += entities[1].position.y;
        camPosition.z += entities[1].position.z;

        // get wave height at boat postion
        // f32 targetHeight = get_wave_height(entities[1].position.x, entities[1].position.y, time);
        // entities[1].position.z = lerp(entities[1].position.z, targetHeight - 0.05f, 0.8f);

        // float boatLength = 1.0f;
        // float boatWidth = 0.2f;
        // float forwardH = get_wave_height(entities[1].position.x + boatLength, entities[1].position.y, time);
        // float backwardH = get_wave_height(entities[1].position.x - boatLength, entities[1].position.y, time);
        // float leftH    = get_wave_height(entities[1].position.x, entities[1].position.y - boatWidth, time);
        // float rightH   = get_wave_height(entities[1].position.x, entities[1].position.y + boatWidth, time);
        // float pitch = atan2f(backwardH - forwardH, boatLength * 10.0f);
        // float roll  = atan2f(leftH - rightH, boatWidth * 10.0f);

        // entities[1].rotation.x = roll * 180.0f / 3.14159f;
        // entities[1].rotation.y = pitch * 180.0f / 3.14159f;

        // Matrix4x4 anotherView = LookAt((Vector3){-2, 0, 0}, entities[1].position, camUp);
        // Matrix4x4 anotherProjection = CreatePrespectiveProjectionMatrix((f32)SCREEN_WIDTH / (f32)SCREEN_HEIGHT, fov, 0.1f, 50.0f);
        
        Matrix4x4 view = LookAt(camPosition, entities[1].position, camUp);
        Matrix4x4 projection = CreatePrespectiveProjectionMatrix((f32)SCREEN_WIDTH / (f32)SCREEN_HEIGHT, fov, 0.01f, 50.0f);

        Vector4 frustumCorners[8] = {0};
        // calculate_frustam_corners_world_space(anotherProjection, anotherView, frustumCorners);
        calculate_frustam_corners_world_space(projection, view, frustumCorners);

        float minX = FLT_MAX, minY = FLT_MAX, minZ = FLT_MAX;
        float maxX = -FLT_MAX, maxY = -FLT_MAX, maxZ = -FLT_MAX;

        Matrix4x4 shadowPassView = LookAt((Vector3){lightPos[0], lightPos[1], lightPos[2]}, (Vector3){0, 0, 0}, (Vector3){0, 0, 1});

        for(u32 n = 0; n < 8; n++) {
            Vector4 cornerLightPos = Matrix4x4MultiplyVector4(shadowPassView, frustumCorners[n]);
            minX = fminf(minX, cornerLightPos.x);
            minY = fminf(minY, cornerLightPos.y);
            minZ = fminf(minZ, cornerLightPos.z);
            maxX = fmaxf(maxX, cornerLightPos.x);
            maxY = fmaxf(maxY, cornerLightPos.y);
            maxZ = fmaxf(maxZ, cornerLightPos.z) + 10;
        }

        // printf("minX: %f, minY: %f, minZ: %f\n", minX, minY, minZ);
        // printf("maxX: %f, maxY: %f, maxZ: %f\n", maxX, maxY, maxZ);

        // Vector4 boxCornersL[8] = {
        //     {minX, minY, minZ, 1.0}, 
        //     {maxX, minY, minZ, 1.0},
        //     {minX, maxY, minZ, 1.0}, 
        //     {maxX, maxY, minZ, 1.0},
        //     {minX, minY, maxZ, 1.0}, 
        //     {maxX, minY, maxZ, 1.0},
        //     {minX, maxY, maxZ, 1.0}, 
        //     {maxX, maxY, maxZ, 1.0},
        // };

        // Matrix4x4 shadowPassViewInv = Matrix4x4Inverse(shadowPassView);

        // for(int n = 0; n < 8; n++) {
        //     boxCornersL[n] = Matrix4x4MultiplyVector4(shadowPassViewInv, boxCornersL[n]);
        // }

        // glUseProgram(debugShader);
        // u32 viewLoc = glGetUniformLocation(debugShader, "view");
        // u32 projLoc = glGetUniformLocation(debugShader, "projection");
        // u32 colLoc = glGetUniformLocation(debugShader, "color");

        // glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);
        // glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);
        // glUniform3fv(colLoc, 1, (f32*)&(Vector3){.x = 1.0f, .y = 0.0f, .z = 0.0f});

        // draw_debug_frustum(frustumCorners, debugShader);

        // glUniform3fv(colLoc, 1, (f32*)&(Vector3){.x = 1.0f, .y = 1.0f, .z = 0.0f});
        // draw_debug_frustum(boxCornersL, debugShader);

        Matrix4x4 shadowPassProjection = CreateOrthoProjectionMatrix(maxX, minX, minY, maxY, minZ, maxZ);
        shadow_pass(entities, entityCount,  shadowFBO, shadowShader, shadowPassProjection, shadowPassView, SCREEN_WIDTH, SCREEN_HEIGHT);

        Matrix4x4 res = Matrix4x4Identity(); 
        res.mat[2][2] = -1.0f;
        f32 waterHeight = 0.0f;
        res.mat[2][3] = 2.0f * waterHeight; 
        Matrix4x4 reflectionView = Matrix4x4Multiply(view, res);
        water_reflection_pass(entities, entityCount, reflectionFBO, projection, reflectionView);

        for (int i = 0; i < entityCount; i++)
        {
            Matrix4x4 scale = Scale(entities[i].scale.x, entities[i].scale.y, entities[i].scale.z);
            Matrix4x4 rotate = Rotate(entities[i].rotation.x, entities[i].rotation.y, entities[i].rotation.z);
            Matrix4x4 translate = Translate(entities[i].position.x, entities[i].position.y, entities[i].position.z);
            Matrix4x4 model = Matrix4x4Multiply(translate, Matrix4x4Multiply(rotate, scale));

            u32 shader = entities[i].shaderProgram;
            
            if (isNoShaderMode) {
                shader = shaderUnlit;
            }
           
            glUseProgram(shader);

            u32 modelLoc = glGetUniformLocation(shader, "model");
            u32 viewLoc = glGetUniformLocation(shader, "view");
            u32 projLoc = glGetUniformLocation(shader, "projection");
            u32 shadowViewLoc = glGetUniformLocation(shader, "lightView");
            u32 shadowProjLoc = glGetUniformLocation(shader, "lightProjection");
            u32 lightPosLoc = glGetUniformLocation(shader, "lightPos");
            u32 lightDirLoc = glGetUniformLocation(shader, "lightDir");
            u32 viewPos = glGetUniformLocation(shader, "viewPos");
            u32 timeLoc = glGetUniformLocation(shader, "time");
            
            glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (f32 *)model.mat);
            
            glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);
            
            glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);
            
            glUniformMatrix4fv(shadowViewLoc, 1, GL_TRUE, (f32 *)shadowPassView.mat);
            
            glUniformMatrix4fv(shadowProjLoc, 1, GL_TRUE, (f32 *)shadowPassProjection.mat);
            
            glUniform3fv(lightPosLoc, 1, &lightPos[0]);
            
            glUniform3fv(lightDirLoc, 1, (f32*)&(Vector3){.x = -lightPos[0], .y = -lightPos[1], .z = -lightPos[2]});
            
            glUniform3fv(viewPos, 1, (f32 *)&camPosition);
                        
            glUniform1f(timeLoc, time);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, entities[i].texture);
            glUniform1i(glGetUniformLocation(shader, "textureData"), 0);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, shadowMap);
            glUniform1i(glGetUniformLocation(shader, "shadowMap"), 1);

            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, reflectionMap);
            glUniform1i(glGetUniformLocation(shader, "reflectionMap"), 2);

            glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);

            u32 outlineColotLoc = glGetUniformLocation(shader, "color");

            if (isNoShaderMode) {
                glUniform3fv(outlineColotLoc, 1, (f32*)&(Vector3){.x = 0.9f, .y = 0.9f, .z = 0.9f});
            }

            glPolygonMode( GL_FRONT_AND_BACK, GL_FILL);
            render(entities[i].mesh, shader, entities[i].texture);
   
            if(isNoShaderMode) {
                glPolygonMode( GL_FRONT_AND_BACK, GL_LINE);
                glEnable(GL_POLYGON_OFFSET_LINE);
                glPolygonOffset(-1.0f, -1.0f);
                glLineWidth(2.0f);
                glUniform3fv(outlineColotLoc, 1, (f32*)&(Vector3){.x = 0.0f, .y = 0.0f, .z = 0.0f});
                render(entities[i].mesh, shader, entities[i].texture);            
            }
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

#ifndef OPENGL_RENDERER_C
#define OPENGL_RENDERER_C

#include "glew.h"

#include "mesh.c"
#include "entity.c"
#include "types.h"
#include "matrix.c"

void render(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

u32 SHADOW_MAP_SIZE = 1024;

void shadow_pass(Entity entities[], u32 entityCount, u32 shadowFBO, u32 shadowShader, Matrix4x4 projection, Matrix4x4 view, u32 screenWidth, u32 screenHeight)  
{
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
    glClear(GL_DEPTH_BUFFER_BIT);

    glUseProgram(shadowShader);

    unsigned int modelLoc = glGetUniformLocation(shadowShader, "model");
    unsigned int viewLoc = glGetUniformLocation(shadowShader, "view");
    unsigned int projLoc = glGetUniformLocation(shadowShader, "projection");
    
    for (int n = 1; n < entityCount; n++)
    {
        Entity entity = entities[n];
        
        Matrix4x4 scale = Scale(entity.scale.x, entity.scale.y, entity.scale.z);
        Matrix4x4 rotate = Rotate(entity.rotation.x, entity.rotation.y, entity.rotation.z);
        Matrix4x4 translate = Translate(entity.position.x, entity.position.y, entity.position.z);
        Matrix4x4 model = Matrix4x4Multiply(translate, Matrix4x4Multiply(rotate, scale));
        
        glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (f32 *)model.mat);        
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);
        
        glBindVertexArray(entity.mesh.vao);
        glDrawElements(GL_TRIANGLES, entity.mesh.indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);

    glDisable(GL_CULL_FACE);
}

#define REFLECTION_MAP_SIZE 1024

void water_reflection_pass(Entity entities[], u32 entityCount, u32 frameBuffer, Matrix4x4 projection, Matrix4x4 view)  
{
    // glEnable(GL_CULL_FACE);
    // glCullFace(GL_BACK);

    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    for (int n = 1; n < entityCount; n++)
    {
        Entity entity = entities[n];
        
        Matrix4x4 scale = Scale(entity.scale.x, entity.scale.y, entity.scale.z);
        Matrix4x4 rotate = Rotate(entity.rotation.x, entity.rotation.y, entity.rotation.z);
        Matrix4x4 translate = Translate(entity.position.x, entity.position.y, entity.position.z);
        Matrix4x4 model = Matrix4x4Multiply(translate, Matrix4x4Multiply(rotate, scale));

        u32 shader = entity.shaderProgram;
        glUseProgram(shader);

        unsigned int modelLoc = glGetUniformLocation(shader, "model");
        unsigned int viewLoc = glGetUniformLocation(shader, "view");
        unsigned int projLoc = glGetUniformLocation(shader, "projection");

        glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (f32 *)model.mat);        
        glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (f32 *)view.mat);
        glUniformMatrix4fv(projLoc, 1, GL_TRUE, (f32 *)projection.mat);

        u32 clippingPlaneLoc = glGetUniformLocation(shader, "clippingPlane");
        glUniform4fv(clippingPlaneLoc, 1, (f32*)&(Vector4){0, 0, 1, 0.001});

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, entity.texture);
        glUniform1i(glGetUniformLocation(shader, "textureData"), 0);
        
        glBindVertexArray(entity.mesh.vao);
        glDrawElements(GL_TRIANGLES, entity.mesh.indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    
    // glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void create_shadow_framebuffer_and_map(u32 *frameBUffer, u32 *texture) {

    glGenFramebuffers(1, frameBUffer);
    glBindFramebuffer(GL_FRAMEBUFFER, *frameBUffer);

    glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    f32 borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    
    glBindFramebuffer(GL_FRAMEBUFFER, *frameBUffer);
    glFramebufferTexture2D(
        GL_FRAMEBUFFER,      
        GL_DEPTH_ATTACHMENT, 
        GL_TEXTURE_2D,       
        *texture,           
        0                    
    );
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void create_reflection_framebuffer_and_texture(u32 *frameBUffer, u32 *texture, u32 screenWidth, u32 screenHeight) {

    glGenFramebuffers(1, frameBUffer);
    glBindFramebuffer(GL_FRAMEBUFFER, *frameBUffer);

    glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, screenWidth, screenHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *texture, 0);

    u32 rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, screenWidth, screenHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

#endif
#ifndef OPENGL_RENDERER_C
#define OPENGL_RENDERER_C

#include "glew.h"

#include "mesh.c"
#include "entity.c"
#include "types.h"
#include "matrix.c"

void Render(Mesh mesh, unsigned int shaderProgram, unsigned int texture)
{
    glBindVertexArray(mesh.vao);
    glUseProgram(shaderProgram);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
}

u32 SHADOW_MAP_SIZE = 512;

void shadow_pass(Entity entities[], u32 entityCount, u32 shadowFBO, u32 shadowShader, Matrix4x4 projection, Matrix4x4 view, u32 screenWidth, u32 screenHeight)  
{
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
    glClear(GL_DEPTH_BUFFER_BIT);

    glUseProgram(shadowShader);

    unsigned int modelLoc = glGetUniformLocation(shadowShader, "model");
    unsigned int viewLoc = glGetUniformLocation(shadowShader, "view");
    unsigned int projLoc = glGetUniformLocation(shadowShader, "projection");
    
    for (int n = 0; n < entityCount; n++)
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
}

#endif
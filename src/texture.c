#ifndef TEXTURE_C
#define TEXTURE_C

#include "glew.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../STB/stb_image.h"

unsigned int CreateTexture(const char *textureFileName)
{
    // loading image into pixel data
    int width = 0;
    int height = 0;
    int channel = 0;
    
    // stbi_set_flip_vertically_on_load(true);
    unsigned char *pixels = stbi_load(textureFileName, &width, &height, &channel, 4);
    
    // printf("channels: %d\n", channel);
    
    // setting up opengl texture
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    
    return texture;
}

#endif
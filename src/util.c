#ifndef UTIL_C
#define UTIL_C

#include "glew.h"
#include "types.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../STB/stb_image_write.h"

void save_depthmap_to_png(u32 shadowFBO, u32 shadowMapSize) {

    u32 width = shadowMapSize;
    u32 height = shadowMapSize;

    float *depthPixels = (float *)malloc(shadowMapSize * shadowMapSize * sizeof(float));
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glReadPixels(0, 0, shadowMapSize, shadowMapSize, GL_DEPTH_COMPONENT, GL_FLOAT, depthPixels);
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

void save_reflection_to_png(u32 fbo, int width, int height) {

    const char* filename = "reflection.png";
    
    // 1. Prepare a buffer on the CPU to hold the pixel data
    // We use 3 channels (RGB) * width * height
    unsigned char* pixels = (unsigned char*)malloc(width * height * 3);

    // 2. Bind the FBO you want to read from
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // 3. Set pixel alignment to 1 (prevents issues if width is not a multiple of 4)
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    // 4. Read the pixels from the color attachment
    // OpenGL reads from the bottom-left by default
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    // 5. Save the data to an image file
    // Note: STB can flip the image for you so it's not upside down!
    stbi_flip_vertically_on_write(1); 
    stbi_write_png(filename, width, height, 3, pixels, width * 3);

    // 6. Cleanup
    free(pixels);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    printf("Reflection saved to %s\n", filename);
}

#endif
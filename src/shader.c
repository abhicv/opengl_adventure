#ifndef SHADER_C
#define SHADER_C

#include <stdio.h>
#include <stdlib.h>
#include "glew.h"

char *LoadFileNullTerminate(const char *shaderFileName)
{
    FILE *shaderFile = fopen(shaderFileName, "rb");
    
    fseek(shaderFile, 0 ,SEEK_END);
    int size = ftell(shaderFile);
    fseek(shaderFile, 0, SEEK_SET);
    
    char *shaderCode = (char*)malloc(sizeof(char) * (size + 1));
    
    fread(shaderCode, size, 1, shaderFile);
    shaderCode[size] = 0;
    
    fclose(shaderFile);
    
    return shaderCode;
}

unsigned int CreateShaderProgram(const char *vertexShaderFile, const char *fragmentShaderFile)
{
    int status = 0;
    char infoLog[512] = {0};
    
    //Shader initialization
    char *fragmentShader = LoadFileNullTerminate(fragmentShaderFile);
    char *vertexShader = LoadFileNullTerminate(vertexShaderFile);
    
    unsigned int vertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderID, 1, &vertexShader, NULL);
    glCompileShader(vertexShaderID);
    
    glGetShaderiv(vertexShaderID, GL_COMPILE_STATUS, &status);
    if(!status)
    {
        glGetShaderInfoLog(vertexShaderID, 512, NULL, infoLog);
        printf("ERROR : vertex shader compilation failed: %s", infoLog);
    }
    status = 0;
    
    unsigned int fragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderID, 1, &fragmentShader, NULL);
    glCompileShader(fragmentShaderID);
    
    glGetShaderiv(fragmentShaderID, GL_COMPILE_STATUS, &status);
    if(!status)
    {
        glGetShaderInfoLog(fragmentShaderID, 512, NULL, infoLog);
        printf("ERROR : fragment shader compilation failed: %s", infoLog);
    }
    status = 0;
    
    //Creating shader program
    unsigned int  shaderProgramID = glCreateProgram();
    glAttachShader(shaderProgramID, vertexShaderID);
    glAttachShader(shaderProgramID, fragmentShaderID);
    glLinkProgram(shaderProgramID);
    
    glGetProgramiv(shaderProgramID, GL_LINK_STATUS, &status);
    if(!status)
    {
        glGetProgramInfoLog(shaderProgramID, 512, NULL, infoLog);
        printf("ERROR : shader program linking failed: %s", infoLog);
    }
    
    glDetachShader(shaderProgramID, vertexShaderID);
    glDetachShader(shaderProgramID, fragmentShaderID);
    glDeleteShader(vertexShaderID);
    glDeleteShader(fragmentShaderID);
    
    free(vertexShader);
    free(fragmentShader);
    
    return shaderProgramID;
}

#endif
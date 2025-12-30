#version 330 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec2 textureCoord;
out vec3 normalOut;
out vec3 color;
out vec3 vPosWorld;

void main()
{
    gl_Position = projection * view * model * vec4(vPosition, 1.0);
    
    vPosWorld = vec3(model * vec4(vPosition, 1.0));
    
    textureCoord = texCoord;
    
    mat4 invTransModel = transpose(inverse(model));
    normalOut = vec3(invTransModel * vec4(normalize(normal), 1.0));
}

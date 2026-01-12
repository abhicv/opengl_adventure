#version 330 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec2 textureCoord;
out vec3 normalOut;
out vec3 fragPos;

void main()
{
    gl_Position = projection * view * model * vec4(vPosition, 1.0);
    textureCoord = texCoord;
    mat3 invTransModel = mat3(transpose(inverse(model)));
    normalOut = normalize(invTransModel * normal);
    fragPos = vec3(model * vec4(vPosition, 1.0));
}

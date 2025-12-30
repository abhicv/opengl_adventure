#version 330 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightProjection;
uniform mat4 lightView;

out vec2 textureCoord;
out vec3 normalOut;
out vec4 fragPosLightSpace;

void main()
{
    gl_Position = projection * view * model * vec4(vPosition, 1.0);
    fragPosLightSpace = lightProjection * lightView * model * vec4(vPosition, 1.0);
    mat3 invTransModel = mat3(transpose(inverse(model)));
    normalOut = normalize(invTransModel * normal);
    textureCoord = texCoord;
}

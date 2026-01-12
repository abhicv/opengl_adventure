#version 330 core

in vec3 textureCoord;

uniform samplerCube cubemap;

out vec4 fragColor;

void main()
{
    vec3 envDir = normalize(textureCoord); 
    vec3 correctedDir = vec3(envDir.x, envDir.z, envDir.y);
    fragColor = vec4(texture(cubemap, correctedDir).rgb, 1.0);
}

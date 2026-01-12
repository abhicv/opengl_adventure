#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec3 fragPos;

uniform sampler2D textureData;
uniform vec3 lightDir;

out vec4 fragColor;

void main()
{
    vec3 ambient = vec3(0.5, 0.5, 0.5);
    float diff = max(dot(normalOut, -lightDir), 0.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);
    fragColor = vec4(diffuse + ambient, 1.0) * texture(textureData, textureCoord);
}
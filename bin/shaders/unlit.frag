#version 330 core

in vec2 textureCoord;

uniform sampler2D textureData;

out vec4 fragColor;

void main()
{
    //fragColor = texture(textureData, textureCoord);
    fragColor = vec4(1.0, 1.0, 1.0, 1.0);
}
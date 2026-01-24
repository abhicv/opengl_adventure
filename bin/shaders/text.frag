#version 330 core

in vec2 TexCoord;
in vec4 Color;

out vec4 fragColor;

uniform sampler2D fontAtlas;

void main()
{    
    float alpha = texture(fontAtlas, TexCoord).r;
    float width = fwidth(alpha);
    alpha = smoothstep(0.5 - width, 0.5 + width, alpha);
    fragColor = vec4(Color.rgb, alpha * Color.a);
}  
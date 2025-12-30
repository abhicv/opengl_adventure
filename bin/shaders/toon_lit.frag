#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec3 fragPos;

uniform sampler2D textureData;
uniform vec3 lightPos;

out vec4 fragColor;

void main()
{    
    vec3 lightDir = normalize(lightPos - fragPos);

    float diff = dot(normalOut, lightDir);
    
    float intensity;
    if (diff > 0.95)      intensity = 1.0;
    else if (diff > 0.5) intensity = 0.7;
    else if (diff > 0.2) intensity = 0.3;
    else                 intensity = 0.1; // Darkest shadow

    vec3 color = texture(textureData, textureCoord).rgb;
    vec3 result = intensity * color;
    
    fragColor = vec4(result, 1.0);
}

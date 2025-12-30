#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec3 fragPos;

uniform sampler2D textureData;
uniform vec3 lightPos;
uniform vec3 viewPos;

out vec4 fragColor;

void main()
{    
    vec3 norm = normalize(normalOut);
    vec3 viewDir = normalize(viewPos - fragPos);
    float edge = dot(norm, viewDir);
        
    vec3 lightDir = normalize(lightPos - fragPos);

    float diff = dot(normalOut, lightDir);
    
    float intensity;
    if (diff > 0.95)      intensity = 1.0;
    else if (diff > 0.5) intensity = 0.7;
    else if (diff > 0.2) intensity = 0.3;
    else                 intensity = 0.1; // Darkest shadow

    vec3 color = texture(textureData, textureCoord).rgb;
    vec3 result = intensity * color;

    if (edge < 0.35) { 
        fragColor = vec4(0.0, 0.0, 0.0, 1.0); 
    } else {
        fragColor = vec4(result, 1.0);
    }
    
    // fragColor = vec4(result, 1.0);
}

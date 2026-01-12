#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec4 fragPosLightSpace;

uniform sampler2D textureData;
uniform sampler2D shadowMap;
uniform vec3 lightDir;

out vec4 fragColor;

float calculate_shadow(vec4 fragPosLightSpace) {
    vec3 fragPositionProj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    fragPositionProj = (fragPositionProj * 0.5) + 0.5;
    float closestDepth = texture(shadowMap, fragPositionProj.xy).r;
    float currentDepth = fragPositionProj.z;
    float shadow = (currentDepth - 0.001) > closestDepth ? 0.0 : 1.0;
    return shadow;
}

void main()
{
    float ambientStrength = 0.5;
    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);    
    float diff = max(dot(normalOut, normalize(-lightDir)), 0.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);    
    float shadow = calculate_shadow(fragPosLightSpace);
    if (shadow == 0.0) {
        diffuse = diffuse * 0.7;
    }
    fragColor = vec4(ambient + (diffuse * shadow), 1.0) * texture(textureData, textureCoord);
}

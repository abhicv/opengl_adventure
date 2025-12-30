#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec4 fragPosLightSpace;

uniform sampler2D textureData;
uniform sampler2D shadowMap;
uniform vec3 lightDir;

out vec4 fragColor;

void main()
{
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);    
    float diff = max(dot(normalOut, normalize(-lightDir)), 0.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);    

    vec3 fragPositionProj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    fragPositionProj = (fragPositionProj * 0.5) + 0.5;

    float shadow = 1.0;

    float closestDepth = texture(shadowMap, fragPositionProj.xy).r;
    float currentDepth = fragPositionProj.z;
    shadow = (currentDepth - 0.0005) > closestDepth ? 0.0 : 1.0;

  //  fragColor = vec4(normalOut, 1.0);

//    fragColor = vec4(vec3(closestDepth * 10), 1.0);
   // fragColor = vec4(fragPositionProj.xy, 0.0, 1.0);
    fragColor = vec4(ambient + (diffuse * shadow), 1.0) * texture(textureData, textureCoord);
}

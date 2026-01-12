#version 330 core

out vec4 fragColor;

in vec2 textureCoord;
in vec3 normalOut;
in vec3 fragPos;
in vec4 fragPosLightSpace;
in vec4 fragPosClipSpace;

uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightDir;
uniform float time;

uniform sampler2D shadowMap;
uniform sampler2D reflectionMap;
uniform samplerCube cubemap;

float calculate_shadow(vec4 fragPosLightSpace) {
    vec3 fragPositionProj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    fragPositionProj = (fragPositionProj * 0.5) + 0.5;
    float closestDepth = texture(shadowMap, fragPositionProj.xy).r;
    float currentDepth = fragPositionProj.z;
    float shadow = (currentDepth) > closestDepth ? 0.0 : 1.0;
    if (fragPositionProj.z > 1.0) {
        shadow = 1.0;
    }
    return shadow;
}

vec3 get_sky_color(vec3 dir) {

    vec3 skyColor    = vec3(0.1, 0.5, 0.9); 
    vec3 horizonColor = vec3(0.6, 0.8, 1.0); 

    float h = clamp(dir.z, 0.0, 1.0);
    vec3 finalColor = mix(horizonColor, skyColor, h);

    float sunDot = dot(dir, normalize(-lightDir));
    
    float sunSize = 0.999; 
    if (sunDot > sunSize) {
        finalColor = vec3(1.0, 0.9, 0.6); 
    }
    
    float glow = pow(max(1.0 - abs(dir.z), 0.0), 4.0);
    finalColor += vec3(1.0, 0.7, 0.3) * glow * 0.3;
    
    return finalColor;
}

void main()
{
    vec3 fdx = dFdx(fragPos);
    vec3 fdy = dFdy(fragPos);
    vec3 faceNormal = normalize(cross(fdx, fdy));
    // vec3 faceNormal = normalOut;

    vec3 viewDir = normalize(viewPos - fragPos);

    float fresnel = dot(viewDir, faceNormal); 
    fresnel = clamp(1.0 - fresnel, 0.0, 1.0);
    fresnel = pow(fresnel, 3.0); 
    
    // environment reflection
    vec3 reflectDir = reflect(normalize(lightDir), faceNormal);
    vec3 envReflectDir = reflect(-viewDir, faceNormal);
    vec3 envReflectColor = get_sky_color(envReflectDir);

    float shadow = calculate_shadow(fragPosLightSpace);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 128.0);
    vec3 specularColor = vec3(1.0, 1.0, 1.0) * spec * shadow;

    // reflection
    vec2 ndc = (fragPosClipSpace.xy / fragPosClipSpace.w) * 0.5 + 0.5;    
    float distortionX = sin(fragPos.x * 10 + time) * 0.005;
    float distortionY = cos(fragPos.y * 10 + time) * 0.005;
    vec2 distortedNDC = ndc + vec2(distortionX, distortionY);
    vec3 reflectionColor = texture(reflectionMap, distortedNDC).rgb;

    vec3 deepBlue = vec3(0.02, 0.1, 0.2);

    vec3 baseColor = mix(deepBlue, envReflectColor, fresnel);
    baseColor = mix(deepBlue, reflectionColor, fresnel);

    if (shadow == 0.0) {
        baseColor = baseColor * 0.7;
    }    

    vec3 finalColor = baseColor + specularColor;

    fragColor = vec4(finalColor, 0.8); 
}

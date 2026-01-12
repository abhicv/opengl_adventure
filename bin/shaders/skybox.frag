#version 330 core
out vec4 fragColor;

in vec3 fragPos;

uniform vec3 lightDir;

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
    vec3 dir = normalize(fragPos);
    vec3 sky_color = get_sky_color(dir);
    fragColor = vec4(sky_color, 1.0);
}
#version 330 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightProjection;
uniform mat4 lightView;
uniform float time;

out vec2 textureCoord;
out vec3 normalOut;
out vec4 fragPosLightSpace;
out vec3 fragPos;
out vec4 fragPosClipSpace;

float hash(float n) {
    return fract(sin(n) * 43758.5453123);
}

float sum_of_sines_waves(vec3 pos, float time, int num_waves) {

    float totalHeight = 0.0;
    
    float amp = 0.08;   
    float freq = 0.8;  
    float speed = 1.0; 
    
    for (int i = 0; i < num_waves; i++) {
        float angle = hash(float(i)) * 6.28318; 
        vec2 dir = normalize(vec2(cos(angle), sin(angle)));
        float wave = sin(dot(pos.xy, dir) * freq + time * speed);
        wave = exp(wave) - 1.0;       
        totalHeight += wave * amp;
        amp *= 0.5;   
        freq *= 2.0;  
        speed *= 1.3; 
    }
    
    return totalHeight;
}

void main()
{
    vec3 pos = vPosition;
            
    pos.z += sum_of_sines_waves(pos, time, 5);

    fragPos = vec3(model * vec4(pos, 1.0));

    gl_Position = projection * view * model * vec4(pos, 1.0);
    fragPosClipSpace = gl_Position;
    
    fragPosLightSpace = lightProjection * lightView * model * vec4(pos, 1.0);

    float dzdx = 0.1 * cos(pos.x * 0.2 + time);       // Change in Z relative to X
    float dzdy = -0.09 * sin(pos.y * 0.3 + time * 1.5); // Change in Z relative to Y    
    vec3 animatedNormal = normalize(vec3(-dzdx, -dzdy, 1.0));

    mat3 invTransModel = mat3(transpose(inverse(model)));
    normalOut = normalize(invTransModel * animatedNormal);
    textureCoord = texCoord;
}

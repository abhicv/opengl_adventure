#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec3 color;
in vec3 vPosWorld;

uniform sampler2D textureData;

out vec4 fragColor;

float yMax = 1.0;
float yMin = 0.0;

float map(float value, float min1, float max1, float min2, float max2) 
{
    return min2 + (value - min1) * (max2 - min2) / (max1 - min1);
}

vec3 FromRedToGreen(float t) 
{
    return vec3(min(1.0, 2.0 - 2.0*t), min(1.0, 2.0*t), 0.0);
}

vec3 FromGreenToBlue( float t ) 
{
    return vec3(0.0, min(1.0, 2.0 - 2.0*t), min(1.0, 2.0*t));
}

vec3 Heat5( float t )
{
    float tt = mod(1.0 - 2.0*t, 1.0);
    return t < 0.5 ? FromGreenToBlue(tt) : FromRedToGreen(tt);
}

void main()
{
    //fragColor = texture(textureData, textureCoord);
    
    fragColor = vec4(normalOut * 0.5f + 0.5f, 1.0);
    
    float a = map(vPosWorld.y, yMin, yMax, 0.0, 1.0);
    //fragColor = vec4(Heat5(a), 1.0);
}

#version 330 core

in vec2 textureCoord;
in vec3 normalOut;
in vec3 fragPos;

uniform sampler2D textureData;
uniform vec3 lightPos;

out vec4 fragColor;

void main()
{
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * vec3(1.0, 1.0, 1.0);
    
    vec3 lightDir = normalize(lightPos - fragPos);
    float diff = max(dot(normalOut, lightDir), 0.0);
    float d = distance(lightPos, fragPos);
    //vec3 diffuse = diff / (d*d) * 40.0f * vec3(1.0, 1.0, 1.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);
    
    //fragColor = texture(textureData, textureCoord);
    
    fragColor = vec4(ambient + diffuse, 1.0) * texture(textureData, textureCoord);
    
    //fragColor = vec4(ambient + diffuse, 1.0) * vec4(1.0f);
    
    //fragColor = vec4(normalOut * 0.5f + 0.5f, 1.0);
}

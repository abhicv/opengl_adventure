#version 330 core

in vec2 textureCoord;
in vec3 fragPos;

uniform sampler2D textureData;
uniform vec3 lightDir;

out vec4 fragColor;

void main()
{
    vec3 fdx = dFdx(fragPos);
    vec3 fdy = dFdy(fragPos);
    vec3 faceNormal = normalize(cross(fdx, fdy));
    vec3 ambient = vec3(0.2, 0.2, 0.2);
    float diff = max(dot(faceNormal, normalize(-lightDir)), 0.0);
    vec3 diffuse = diff * vec3(1.0, 1.0, 1.0);

    vec3 color = vec3(0.0, 0.0, 0.6);

    if (fragPos.z > 3.0) {
        color = vec3(1.0, 1.0, 1.0);
    } else if (fragPos.z > 2.0) {
        color = vec3(0.431, 0.427, 0.392);
    } else if (fragPos.z > -0.5) {
        color = vec3(0.0, 1.0, 0.0);
    }

    fragColor = vec4(diffuse + ambient, 1.0) * vec4(color, 1.0);
    // fragColor = vec4(diffuse + ambient, 1.0) * texture(textureData, textureCoord);
}
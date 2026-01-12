#version 330 core

layout(location = 0) in vec3 vPosition;

uniform mat4 view;
uniform mat4 projection;

out vec3 textureCoord;

void main()
{
    mat4 nview = mat4(mat3(view));
    vec4 pos = projection * nview * vec4(vPosition, 1.0);
    gl_Position = pos.xyww;
    textureCoord = vPosition;
}

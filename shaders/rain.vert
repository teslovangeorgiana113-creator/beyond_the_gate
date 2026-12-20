#version 410 core

layout(location = 0) in vec3 vPosition;

uniform mat4 view;
uniform mat4 projection;

out vec3 fragmentPosEye;

void main()
{
    vec4 positionEye = view * vec4(vPosition, 1.0);

    fragmentPosEye = positionEye.xyz;

    gl_Position = projection * positionEye;
}
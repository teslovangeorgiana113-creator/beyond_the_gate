#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec3 fragmentPosEye;

void main()
{
    vec4 position = model * vec4(vPosition, 1.0);

    fragmentPosEye = vec3(view * position);

    worldPosition = position.xyz;

    worldNormal = transpose(inverse(mat3(model))) * vNormal;

    gl_Position = projection * view * position;
}
#version 410 core

out vec3 fragmentPosEye;

layout(location = 0) in vec3 vPosition;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    //Calculam pozitia in spatiul camera
    vec4 positionEye = view * model * vec4(vPosition, 1.0);
    //O folosim pentru ceata
    fragmentPosEye = positionEye.xyz;
    //O folosim pentru proiectie
    gl_Position = projection * positionEye;
}
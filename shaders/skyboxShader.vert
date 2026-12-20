#version 410 core

layout (location = 0) in vec3 vertexPosition;
out vec3 textureCoordinates;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

void main()
{
    vec4 tempPos = projection * view * vec4(vertexPosition, 1.0);
    gl_Position = tempPos.xyww; //Dupa impartirea la w, vom avea z = 1, deci plasam skybox-ul la adancimea maxima
    textureCoordinates = vertexPosition;
}

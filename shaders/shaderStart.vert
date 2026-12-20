#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;

void main() 
{
	//pozitia in sistemul camerei (pentru iluminare) -> pentru calculele fragment shaderului
	fPosEye = view * model * vec4(vPosition, 1.0f);
	//Normala transformata in sistemul camerei (pastram relatia de perpendicularitate)
	fNormal = normalize(normalMatrix * vNormal);
	//coordonatele de textura sunt primite pt fiecare vf. si transmise fragment shaderului
	fTexCoords = vTexCoords;
	//pozitia in coordonate de decupare (pentru desenare) -> pentru pipeline
	//Unde apare pe ecran
	gl_Position = projection * view * model * vec4(vPosition, 1.0f);
	//pozitia transformata in spatiul luminii (pentru umbre)
	//Cum e vizibilitatea lui dinspre lumina directionala
	fragPosLightSpace = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);
}

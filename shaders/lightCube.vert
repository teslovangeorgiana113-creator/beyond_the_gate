#version 410 core

//datele primite sunt atributele varfurilor
layout(location=0) in vec3 vPosition; //pozitia
layout(location=1) in vec3 vNormal; //normala
layout(location=2) in vec2 vTexCoords; //coordonate de textura
//locatia atributului realizeaza corespondenta

//atribut -> ofera date asociate fiecarui varf
//uniforma -> ofera o valoare comuna pentru invocarile shaderului in cadrul unei comenzi de desenare
//Pozitia varfurilor difera, dar matricea model e aceeasi pentru toate varfurile obiectului desenat prin acelasi apel

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

//Functia executata pentru etapa shaderului: construieste un punct in coord. omogene,
//aplica transformarile pentru a obtine pozitia in coordonate de decupare
void main() 
{
	//gl_Position e un nume predefinit
	gl_Position = projection * view * model * vec4(vPosition, 1.0f);
}

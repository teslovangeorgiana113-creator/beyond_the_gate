//
//  main.cpp
//  OpenGL Advances Lighting
//
//  Created by CGIS on 28/11/16.
//  Copyright � 2016 CGIS. All rights reserved.
//

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "SkyBox.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"
#include "CameraTour.hpp"
#include <cmath>
#include <algorithm>

#include <iostream>
#include <string>
#include "miniaudio.h"

#include <vector>
#include <random>

int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

const unsigned int SHADOW_WIDTH = 4096;
const unsigned int SHADOW_HEIGHT = 4096;

glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;
glm::mat4 projection;
GLuint projectionLoc;
glm::mat3 normalMatrix;
GLuint normalMatrixLoc;
glm::mat4 lightRotation;

glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;

gps::Camera myCamera(
	glm::vec3(0.0f, 3.0f, 16.0f),  // pozitia camerei
	glm::vec3(-5.0f, 4.0f, 0.0f),  // punctul spre care priveste
	glm::vec3(0.0f, 1.0f, 0.0f)    // directia verticala/sus
);
//Limitele terenului exportat din Blender in coordonate OpenGL
const float MAP_MIN_X = -28.67f;
const float MAP_MAX_X = 27.50f;

const float MAP_MIN_Z = -39.50f;
const float MAP_MAX_Z = 17.58f;

//Camera se opreste inainte de marginea geometriei
const float MAP_MARGIN = 1.0f;
//Pastram camera la min 0.35 unitati deasupra terenului
const float CAMERA_GROUND_CLEARANCE = 0.35f;

float cameraSpeed = 0.01f;

float yaw = -90.0f;
float pitch = -37.7f;

float mouseSensitivity = 0.1f;

double lastMouseX = 0.0;
double lastMouseY = 0.0;

bool firstMouse = true;

//pastram starea tastelor intre cadre
bool pressedKeys[1024];
GLfloat lightAngle;

gps::SkyBox mySkyBox;
gps::Shader skyboxShader;
gps::Model3D casaStatica;
gps::Model3D usaIntrare;

gps::Model3D patefonCorp;
gps::Model3D patefonDisc;

glm::vec3 recordPivot(2.106f, 0.786f, -3.722f);

bool recordPlaying = false;
float recordAngle = 0.0f;

const float recordRotationSpeed = 180.0f; // grade/secunda

gps::Model3D poarta;

glm::vec3 gatePivot(6.098f, -1.135f, 3.02f);

bool gateOpen = false;
float gateAngle = 0.0f;

const float gateOpenAngle = 90.0f;
const float gateAngularSpeed = 60.0f;

const float gateRotationSign = 1.0f;

//Muzica
ma_engine audioEngine;
ma_sound recordMusic;

bool audioEngineReady = false;
bool recordMusicReady = false;

// Pivotul convertit din coordonatele Blender in coordonatele OBJ
glm::vec3 doorPivot(-5.981f, -0.09646f, 0.8049f);

bool doorOpen = false;//deschisa sau inchisa
float doorAngle = 0.0f;//unghiul la care se afla

const float doorOpenAngle = 90.0f;//cat vreau sa o dechid
const float doorAngularSpeed = 60.0f; //viteza de rotatie -> grade pe secunda

gps::Model3D sunSphere; 
gps::Model3D screenQuad;

gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;

GLuint shadowMapFBO;
GLuint depthMapTexture;

bool showDepthMap;

//Becuri si intrerupatoare
struct PointLight {
	glm::vec3 position;
	glm::vec3 switchPosition;
	glm::vec3 color;
	bool enabled;
};

const int POINT_LIGHT_COUNT = 3;

PointLight pointLights[POINT_LIGHT_COUNT] = {
	// Bucatarie
	{
		glm::vec3(1.862f, 2.403f, -5.733f),
		glm::vec3(2.998f, 1.007f, -0.3612f),
		glm::vec3(1.0f, 0.71f, 0.76f),
		false
	},

	// Hol etaj, controlat de langa scara
	{
		glm::vec3(-2.364f, 5.71f, -6.423f),
		glm::vec3(-0.7633f, 1.792f, -1.693f),
		glm::vec3(1.0f, 0.82f, 0.60f),
		false
	},

	// Camera etaj
	{
		glm::vec3(-6.313f, 5.723f, -1.203f),
		glm::vec3(-5.437f, 4.316f, -5.016f),
		glm::vec3(1.0f, 0.82f, 0.60f),
		false
	}
};

//Teren si vegetatie
//Teren
gps::Model3D valleyTeren;
//Pietre
gps::Model3D valleyPietre;
//Copaci fara frunze
gps::Model3D valleyCopaciFaraFrunze;
//Copaci cu frunze
gps::Model3D valleyCopaciCuFrunze;
//Iarba
gps::Model3D valleyIarba;
//Apa
gps::Model3D valleyApa;
gps::Shader waterShader;
//Geamuri
gps::Shader glassShader;

//variabila globala pentru memorarea modului ales (solid, wireframe sau punctiform)
GLenum renderMode = GL_FILL;

//Variabile pentru ceata
bool fogEnabled = true;//activam si dezactivam efectul
float fogDensity = 0.025f;//controlam cat de repede sipar detaliile cu distanta

glm::vec3 fogColor(0.55f, 0.48f, 0.52f);//culoarea spre care tind obiectele indepartate

//Variabile si structura pentru picaturile de ploaie
struct RainDrop {
glm::vec3 position;//pozitia in coordonatele lumii, capatul inferior
float speed;//viteza de cadere, in unitati/sec
float length;//lungimea segmentului care reprezinta picatura
float impactHeight;//inaltimea de regenerare a picaturii
};

const int RAIN_DROP_COUNT = 900;

bool rainEnabled = false;

std::vector<RainDrop> rainDrops;

//Generator de numere pseudoaleatoare
std::mt19937 rainGenerator(std::random_device{}());

GLuint rainVAO = 0;//cum citim coordonatele
GLuint rainVBO = 0;//coordonatele capetelor segmentelor

gps::Shader rainShader;

//T: automatic presentation through five exterior viewpoints
gps::CameraTour presentationTour;

//Turnul schimba pozitia si tinta, trebuie sa le sincronizam cu orientarea actuala
void syncManualCameraAngles() {
    glm::vec3 direction = myCamera.getDirection();
    float vertical = direction.y;
	//Domeniul de definire a functiilor
    if (vertical > 1.0f) vertical = 1.0f;
    if (vertical < -1.0f) vertical = -1.0f;
	//Inversul formulelor folosite in Camrea::rotate
    yaw = glm::degrees(std::atan2(direction.z, direction.x));
    pitch = glm::degrees(std::asin(vertical));
    // Resetam istoricul cursorului, evitand folosirea unei diferente fata de o pozitie veche -> evitam un jump
    firstMouse = true;
}

//Facem legatura dintre clasele CameraTour si Camera
void applyPresentationPose() {
    const gps::TourPose& pose = presentationTour.pose();
    myCamera.setPose(
        glm::vec3(pose.position[0], pose.position[1], pose.position[2]),
        glm::vec3(pose.target[0], pose.target[1], pose.target[2])
    );
    syncManualCameraAngles();
}


GLenum glCheckError_(const char *file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
	//Dimensiunile framebufferului, in pixeli
	retina_width = width;
	retina_height = height;

	glfwGetWindowSize(window,&glWindowWidth,&glWindowHeight);

	//La minimizare, dimensiunile pot deveni zero
	if (width <= 0 || height <= 0) {
		return;
	}

	//Actualizam regiunea de dsesenare: viewport -> stabileste regiunea de pixeli in care desenam
	glViewport(0, 0, width, height);

	//Recalculam perspectiva> proiectia -> stabileste perspectiva si proportiile geometriei
	projection = glm::perspective(glm::radians(45.0f),static_cast<float>(width) / height,0.1f,1000.0f);

	//Matricea noua trebuie trimisa shader-ului
	//Actualizam fiecare program inainte sa ii actualizam uniforma
	myCustomShader.useShaderProgram();
	glUniformMatrix4fv(projectionLoc,1,GL_FALSE,glm::value_ptr(projection));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram,"projection"),1,GL_FALSE,glm::value_ptr(projection));
}

//Functie care ia val random din intervalul cerut
float randomRainValue(float minimum, float maximum)
{
	std::uniform_real_distribution<float> distribution(
		minimum,
		maximum
	);

	return distribution(rainGenerator);
}

//Calcularea suprafetei de impact pentru picatura
float computeRainImpactHeight(float x, float z)
{
	//Pornim de la o val de rezerva
	float impactHeight = -1.36f;
	float surfaceHeight = 0.0f;

	//Daca exista teren la (x,z), folosim inaltimea lui
	if (valleyTeren.getHeightAt(x, z, surfaceHeight)) {
		impactHeight = surfaceHeight;
	}

	//Alegem cea mai inalta suprafata a casei sau terenului
	if (casaStatica.getHeightAt(x, z, surfaceHeight)) {
		impactHeight = (std::max)(
			impactHeight,
			surfaceHeight
			);
	}

	//O mica distanta evita patrunderea vizuala in suprafata
	return impactHeight + 0.02f;
}

//Modificam picatura initiala
void resetRainDrop(RainDrop& drop, bool initial)
{
	//Ramanem in limitele mapei
	if (initial) {
		drop.position.x = randomRainValue(
			MAP_MIN_X + MAP_MARGIN,
			MAP_MAX_X - MAP_MARGIN
		);

		drop.position.z = randomRainValue(
			MAP_MIN_Z + MAP_MARGIN,
			MAP_MAX_Z - MAP_MARGIN
		);

		drop.impactHeight = computeRainImpactHeight(
			drop.position.x,
			drop.position.z
		);
	}

	drop.speed = randomRainValue(7.0f, 12.0f);
	drop.length = randomRainValue(0.15f, 0.35f);

	//Pornirea trebuie sa fie mereu deasupra suprafetei
	float minimumSpawnY = (std::max)(
		18.0f,
		drop.impactHeight + 1.0f
		);

	float maximumSpawnY = minimumSpawnY + 4.0f;

	if (initial) {
		//Umplem numai spatiul aflat DEASUPRA suprafetei
		//La inceput umplem volumul cu picaturi
		//ca ploaia sa nu porneasca intr-un singur strat
		drop.position.y = randomRainValue(
			drop.impactHeight + 0.05f,
			maximumSpawnY
		);
	}
	else {
		drop.position.y = randomRainValue(
			minimumSpawnY,
			maximumSpawnY
		);
	}
}

//Initializarea particulelor
void initRain()
{
	rainDrops.resize(RAIN_DROP_COUNT);

	for (auto& drop : rainDrops) {
		resetRainDrop(drop, true);
	}

	std::cout << "Particule de ploaie initializate: "
		<< rainDrops.size()
		<< std::endl;
}

void updateRain(float deltaTime)
{
	if (!rainEnabled) {
		return;
	}

	for (auto& drop : rainDrops) {
		//Ex: la viteza 10 si un cadru de 0.016 sec, picatura coboara cu 0.16 unitati
		drop.position.y -= drop.speed * deltaTime;

		//Daca picatura ajunge la inaltimea limita, atunci o resetam
		if (drop.position.y <= drop.impactHeight) {
			resetRainDrop(drop, false);
		}
	}
}

//key = codul tastei
void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    //Tasta pentru turul scenei din 5 puncte distincte
	if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        if (presentationTour.isActive()) {
            presentationTour.stop();
            syncManualCameraAngles();
            std::cout << "Tur oprit. Control manual din pozitia curenta." << std::endl;
        }
        else {
            presentationTour.start();
            applyPresentationPose();
            std::cout << "Tur automat pornit: 5 cadre, aproximativ 28 secunde. T = oprire." << std::endl;
        }
        return;
    }
	//Tasta pentru activarea si dezactivarea cetii
	if (key == GLFW_KEY_G && action == GLFW_PRESS) {
		fogEnabled = !fogEnabled;
		std::cout << "Ceata: "
			<< (fogEnabled ? "pornita" : "oprita")
			<< std::endl;
	}
	//Tasta pentru activarea si dezactivarea ploii
	if (key == GLFW_KEY_R && action == GLFW_PRESS) {
		rainEnabled = !rainEnabled;

		std::cout << "Ploaie: "
			<< (rainEnabled ? "pornita" : "oprita")
			<< std::endl;
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GL_TRUE);
	}

	if (key == GLFW_KEY_M && action == GLFW_PRESS) {
		showDepthMap = !showDepthMap;
	}

	//deschidem usa de la intrare si poarta doar daca suntem la 2,5 unitati fata de ele
	if (key == GLFW_KEY_F && action == GLFW_PRESS) {
		glm::vec3 cameraPosition = myCamera.getPosition();

		//Puncte fixe aflate aproximativ la inaltimea manerelor
		glm::vec3 doorInteractionPoint =
			doorPivot + glm::vec3(0.0f, 1.0f, 0.0f);

		glm::vec3 gateInteractionPoint =
			gatePivot + glm::vec3(0.0f, 1.0f, 0.0f);

		float doorDistance = glm::distance(
			cameraPosition, doorInteractionPoint
		);

		float gateDistance = glm::distance(
			cameraPosition, gateInteractionPoint
		);

		const float interactionRadius = 2.5f;

		if (doorDistance <= interactionRadius &&
			doorDistance <= gateDistance) {

			doorOpen = !doorOpen;
		}
		else if (gateDistance <= interactionRadius) {
			gateOpen = !gateOpen;
		}
	}
	//Verificam daca am apasat intrerupatorul
	if (key == GLFW_KEY_L && action == GLFW_PRESS) {
		glm::vec3 cameraPosition = myCamera.getPosition();

		const float interactionRadius = 1.5f;

		int closestSwitch = -1;
		float closestDistance = interactionRadius;

		//daca unul dintre intrerupatoare a fost aprins
		for (int i = 0; i < POINT_LIGHT_COUNT; i++) {
			float distanceToSwitch = glm::distance(
				cameraPosition,
				pointLights[i].switchPosition
			);

			if (distanceToSwitch <= closestDistance) {
				closestDistance = distanceToSwitch;
				closestSwitch = i;
			}
		}

		//daca nu am gasit niciun intrerupator
		if (closestSwitch != -1) {
			PointLight& light = pointLights[closestSwitch];
			light.enabled = !light.enabled;

			std::cout << "Bec " << closestSwitch + 1 << ": "
				<< (light.enabled ? "aprins" : "stins")
				<< std::endl;
		}
	}

	//Verificam daca am pornit sau oprit patefonul (current state si previous state)
	if (key == GLFW_KEY_P && action == GLFW_PRESS) {
		float distanceToRecord = glm::distance(
			myCamera.getPosition(),
			recordPivot
		);

		if (distanceToRecord <= 2.0f) {
			bool nextPlaying = !recordPlaying;

			if (recordMusicReady) {
				ma_result result;

				if (nextPlaying) {
					result = ma_sound_start(&recordMusic);
				}
				else {
					result = ma_sound_stop(&recordMusic);
				}

				if (result != MA_SUCCESS) {
					std::cerr << "Eroare la controlul muzicii: "
						<< result << std::endl;
					return;
				}
			}

			recordPlaying = nextPlaying;
		}
	}

	//Taste pentru cele 3 moduri de afisare
	if (action == GLFW_PRESS) {
		if (key == GLFW_KEY_1) {
			renderMode = GL_FILL;
		}

		if (key == GLFW_KEY_2) {
			renderMode = GL_LINE;
		}

		if (key == GLFW_KEY_3) {
			renderMode = GL_POINT;
		}
	}

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			pressedKeys[key] = true;
		else if (action == GLFW_RELEASE)
			pressedKeys[key] = false;
	}
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (presentationTour.isActive()) {
        firstMouse = true;
        return;
    }

	//Rotim camera doar atat timp cat tinem butonul apasat butonul drept
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)
		!= GLFW_PRESS) {

		firstMouse = true;
		return;
	}

	//La inceputul unei noi secvente de rotire> memoram pozitia curenta si NU rotim inca -> evitarea unui salt
	if (firstMouse) {
		lastMouseX = xpos;
		lastMouseY = ypos;
		firstMouse = false;
		return;
	}
	//Calculam deplasarea
	float offsetX = static_cast<float>(xpos - lastMouseX);
	float offsetY = static_cast<float>(lastMouseY - ypos);
	//Memoram noua pozitie
	lastMouseX = xpos;
	lastMouseY = ypos;

	yaw += offsetX * mouseSensitivity;
	pitch += offsetY * mouseSensitivity;

	//Evitam rasturnarea camerei cand privim vertical
	//La 90 de grade, directia privirii || directia verticala -> produs vectorial nul
	if (pitch > 89.0f) {
		pitch = 89.0f;
	}

	if (pitch < -89.0f) {
		pitch = -89.0f;
	}

	myCamera.rotate(pitch, yaw);
}

//Vrem sa nu verificam daca suntem in casa
bool isInsideHouseArea(const glm::vec3& position)
{
	// Dreptunghi aproximativ care cuprinde casa.
	return position.x >= -14.5f &&
		position.x <= 4.5f &&
		position.z >= -13.5f &&
		position.z <= 4.5f;
}

//Deplasarea limitata de marginile scenei
void moveCameraWithinMap(gps::MOVE_DIRECTION direction,float speed)
{
	glm::vec3 oldPosition = myCamera.getPosition();

	//Deplasarea deja implementata in Camera
	myCamera.move(direction, speed);

	glm::vec3 proposedPosition = myCamera.getPosition();

	//Pastram directia privirii inainte de corectarea pozitiei
	glm::vec3 lookDirection = myCamera.getDirection();

	glm::vec3 allowedPosition = proposedPosition;

	//clamp ne ajuta sa pastram x si y in intervalele permise
	//si SA NU SCHIMBE ORIENTAREA cand atingem marginea
	allowedPosition.x = glm::clamp(
		proposedPosition.x,
		MAP_MIN_X + MAP_MARGIN,
		MAP_MAX_X - MAP_MARGIN
	);

	allowedPosition.z = glm::clamp(
		proposedPosition.z,
		MAP_MIN_Z + MAP_MARGIN,
		MAP_MAX_Z - MAP_MARGIN
	);

	if (allowedPosition.x != proposedPosition.x ||
		allowedPosition.z != proposedPosition.z) {

		static bool reportedMapLimit = false;

		if (!reportedMapLimit) {
			std::cout
				<< "Limita hartii: pozitie propusa X="
				<< proposedPosition.x
				<< ", Z=" << proposedPosition.z
				<< std::endl;

			reportedMapLimit = true;
		}
	}

	//Verificam daca suntem suficient de sus
	float terrainHeight = 0.0f;

	bool hasGround = valleyTeren.getHeightAt(
		allowedPosition.x,
		allowedPosition.z,
		terrainHeight
	);

	if (hasGround) {
		float minimumY =
			terrainHeight + CAMERA_GROUND_CLEARANCE;

		allowedPosition.y = (std::max)(
			allowedPosition.y,
			minimumY
			);
	}
	else if (isInsideHouseArea(allowedPosition)) {
		//Terenul poate lipsi sub casa
		//Folosim o limita inferioara de siguranta
		//fara sa blocam deplasarea prin camere
		const float safetyGroundY = -1.36f;

		allowedPosition.y = (std::max)(
			allowedPosition.y,
			safetyGroundY + CAMERA_GROUND_CLEARANCE
			);
	}
	else {
		//In exterior respingem deplasarea spre zone fara teren
		allowedPosition = oldPosition;
	}

	myCamera.setPose(
		allowedPosition,
		allowedPosition + lookDirection
	);
}

void processMovement()
{
	//Masurarea timpului pentru un cadru
	static double previousTime = glfwGetTime();
	double currentTime = glfwGetTime();
	//calculam timpul dintre 2 actualizari
	float deltaTime = static_cast<float>(currentTime - previousTime);
	previousTime = currentTime;

	//Limitam salturile dupa o pauza sau mutarea ferestrei
	//60 FPS -> 1/60 s = 0.05 unitati
	if (deltaTime > 0.05f) {
		deltaTime = 0.05f;
	}

	updateRain(deltaTime);

	float movementSpeed = 3.0f; //unitati pe secunda

	//Verificam dechiderea usii
	float targetAngle = doorOpen ? doorOpenAngle : 0.0f;
	float angleStep = doorAngularSpeed * deltaTime;

	if (doorAngle < targetAngle) {
		doorAngle += angleStep;

		if (doorAngle > targetAngle) {
			doorAngle = targetAngle;
		}
	}
	else if (doorAngle > targetAngle) {
		doorAngle -= angleStep;

		if (doorAngle < targetAngle) {
			doorAngle = targetAngle;
		}
	}

	//Verificam deschiderea portii
	float gateTargetAngle = gateOpen ? gateOpenAngle : 0.0f;
	float gateAngleStep = gateAngularSpeed * deltaTime;

	if (gateAngle < gateTargetAngle) {
		gateAngle += gateAngleStep;

		if (gateAngle > gateTargetAngle) {
			gateAngle = gateTargetAngle;
		}
	}
	else if (gateAngle > gateTargetAngle) {
		gateAngle -= gateAngleStep;

		if (gateAngle < gateTargetAngle) {
			gateAngle = gateTargetAngle;
		}
	}

	//Viteza patefonului (discul ramane la unghiul curent la oprire)
	if (recordPlaying) {
		recordAngle += recordRotationSpeed * deltaTime;

		if (recordAngle >= 360.0f) {
			recordAngle -= 360.0f;
		}
	}

	//Marim viteza cu SHIFT
	if (pressedKeys[GLFW_KEY_LEFT_SHIFT]) {
		movementSpeed = 9.0f;
	}

	//Calculam distanta de deplasare pentru un cadru
	cameraSpeed = movementSpeed * deltaTime;

	//Deplasarea luminii directionale (soarele)
	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= 1.0f;		
	}

	if (pressedKeys[GLFW_KEY_K]) {
		lightAngle += 1.0f;
	}

    // Object animations and light controls above continue during the tour
    // Only manual camera motion is bypassed here
    if (presentationTour.isActive()) {
        presentationTour.update(deltaTime);
        applyPresentationPose();
        if (!presentationTour.isActive()) {
            std::cout << "Tur automat incheiat. Control manual din ultimul cadru." << std::endl;
        }
        return;
    }

	if (pressedKeys[GLFW_KEY_W]) {
		moveCameraWithinMap(gps::MOVE_FORWARD, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_S]) {
		moveCameraWithinMap(gps::MOVE_BACKWARD, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_A]) {
		moveCameraWithinMap(gps::MOVE_LEFT, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_D]) {
		moveCameraWithinMap(gps::MOVE_RIGHT, cameraSpeed);
	}
}

bool initOpenGLWindow()
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: could not start GLFW3\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    
    //Adaptarea dimensiunii ferestrei la scalarea monitorului
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    //Un framebuffer capabil de afișare sRGB
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

    //Multisampling cu patru eșantioane, pentru netezirea marginilor
    glfwWindowHint(GLFW_SAMPLES, 4);

	//Posibilitatea redimensionării ferestrei
	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

	//Fereastra creata
	glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "Dincolo de Poarta", NULL, NULL);
	if (!glWindow) {
		fprintf(stderr, "ERROR: could not open window with GLFW3\n");
		glfwTerminate();
		return false;
	}

	//Inregistrarea callback-urilor
	//callback = functie pe care GLFW o apeleaza cand se produce evenimentul corespunzator
	glfwSetFramebufferSizeCallback(glWindow,windowResizeCallback);
	glfwSetKeyCallback(glWindow, keyboardCallback);
	glfwSetCursorPosCallback(glWindow, mouseCallback);

	glfwMakeContextCurrent(glWindow);

	glfwSwapInterval(1);

#if not defined (__APPLE__)
    // start GLEW extension handler
    glewExperimental = GL_TRUE;
    glewInit();
#endif

	// get version info
	const GLubyte* renderer = glGetString(GL_RENDERER); // get renderer string
	const GLubyte* version = glGetString(GL_VERSION); // version as a string
	printf("Renderer: %s\n", renderer);
	printf("OpenGL version supported %s\n", version);

	//for RETINA display
	glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

	return true;
}

void initOpenGLState()
{
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);//culoare folosita la curatarea buffer-ului de culoare
	glViewport(0, 0, retina_width, retina_height);//regiunea in care sunt mapate coordonatele normalizate

	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face 
	glCullFace(GL_BACK); // cull back face (eliminarea fetelor posterioare)
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_FRAMEBUFFER_SRGB);
}

void initObjects() {
	casaStatica.LoadModel(
        "objects/Casa/Casa_Statica/Casa.obj",
        "objects/Casa/Casa_Statica/",
        { "Ground", "Ground_Plane" }
    );
	usaIntrare.LoadModel("objects/Casa/Usa_Intrare/Usa_Intrare.obj");
	sunSphere.LoadModel("objects/Soare/Soare.obj");
	screenQuad.LoadModel("objects/quad/quad.obj");
	poarta.LoadModel("objects/Casa/Poarta/Poarta.obj");
	patefonCorp.LoadModel("objects/Patefon/Corp/Corp.obj");
	patefonDisc.LoadModel("objects/Patefon/Disc/Disc.obj");
	valleyTeren.LoadModel("objects/Valley/Teren/Teren.obj");
	valleyPietre.LoadModel("objects/Valley/Pietre/Pietre.obj");
	valleyCopaciFaraFrunze.LoadModel("objects/Valley/Copaci_Fara_Frunze/Copaci_Fara_Frunze.obj");
	valleyCopaciCuFrunze.LoadModel("objects/Valley/Copaci_Cu_Frunze/Copaci_Cu_Frunze.obj");
	valleyIarba.LoadModel("objects/Valley/Vegetatie_Iarba/Vegetatie_Iarba.obj");
	valleyApa.LoadModel("objects/Valley/Apa/Apa.obj");
}

void initSkybox() {
    // Ordinea fetelor din lab 10: +X, -X, +Y, -Y, +Z, -Z
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/right.tga");
    faces.push_back("skybox/left.tga");
    faces.push_back("skybox/top.tga");
    faces.push_back("skybox/bottom.tga");
    faces.push_back("skybox/back.tga");
    faces.push_back("skybox/front.tga");
    mySkyBox.Load(faces);
}

void initShaders() {
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
	myCustomShader.loadShader("shaders/shaderStart.vert", "shaders/shaderStart.frag");
	myCustomShader.useShaderProgram();
	lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
	lightShader.useShaderProgram();
	screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
	screenQuadShader.useShaderProgram();
	depthMapShader.loadShader("shaders/depthMap.vert","shaders/depthMap.frag");
	waterShader.loadShader("shaders/water.vert","shaders/water.frag");
	glassShader.loadShader("shaders/glass.vert","shaders/glass.frag");
	rainShader.loadShader("shaders/rain.vert","shaders/rain.frag");
}

void initUniforms() {
	myCustomShader.useShaderProgram();

	glUniform1i(
		glGetUniformLocation(
			myCustomShader.shaderProgram,
			"specularTexture"
		),
		0
	);

	model = glm::mat4(1.0f);
	modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	
	//inversa transpusa pastreaza perpendicularitatea pe tangenta suprafetei transformate
	normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
	glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	
	projection = glm::perspective(glm::radians(45.0f), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
	projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	//set the light direction (direction towards the light)
	lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");	
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

	//set light color
	lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
	lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO()
{
	//shadowMapFBO -> configureaza destinatia desenarii
	// depthMapTexture -> pstreaza valorile de adancime rezultate
	// Create the framebuffer object
	glGenFramebuffers(1, &shadowMapFBO);

	// Create and allocate the depth texture
	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);

	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		GL_DEPTH_COMPONENT24,//adancimea e stocata pe 24 de biti
		SHADOW_WIDTH,//dimensiunile stabilesc nr. de texeli ai hartii
		SHADOW_HEIGHT,
		0,
		GL_DEPTH_COMPONENT,
		GL_FLOAT,
		nullptr
	);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(
		GL_TEXTURE_2D,
		GL_TEXTURE_BORDER_COLOR,
		borderColor
	);

	// Attach the depth texture to the framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);

	glFramebufferTexture2D(
		GL_FRAMEBUFFER,
		GL_DEPTH_ATTACHMENT,
		GL_TEXTURE_2D,
		depthMapTexture,
		0
	);

	// This framebuffer stores depth only
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "Shadow framebuffer is incomplete!" << std::endl;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

//Construim punctul de vedere al luminii
glm::mat4 computeLightSpaceTrMatrix()
{
	//Avem o camera auxiliara orientata dupa directia rotita a soarelui

	glm::mat4 rotation = glm::rotate(
		glm::mat4(1.0f),
		glm::radians(lightAngle),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	glm::vec3 rotatedLightDir = glm::vec3(
		rotation * glm::vec4(lightDir, 0.0f)
	);

	//Centrul zonei pentru care calculam umbrele
	glm::vec3 sceneCenter(-0.6f, 3.0f, -11.0f);

	//Pozitia camerei care construieste harta de umbre
	//Pastram directia luminii, dar o plasam suficient de departe
	glm::vec3 lightPosition =
		sceneCenter + glm::normalize(rotatedLightDir) * 100.0f;

	//matricea de vedere
	glm::mat4 lightView = glm::lookAt(
		lightPosition,
		sceneCenter,
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	//proiectia ortografica (modelam razele paralele ale luminii directionale)
	glm::mat4 lightProjection = glm::ortho(
		-45.0f, 45.0f,
		-45.0f, 45.0f,
		0.1f, 220.0f
	);

	//transformarea completa a luminii
	return lightProjection * lightView;
}

void drawObjects(gps::Shader shader, bool depthPass) {
	
	shader.useShaderProgram();

	GLint currentModelLoc =
		glGetUniformLocation(shader.shaderProgram, "model");

	GLint currentNormalLoc = -1;

	if (!depthPass) {
		currentNormalLoc = glGetUniformLocation(shader.shaderProgram,"normalMatrix");
	}

	// Casa statica pastreaza coordonatele din export
	model = glm::mat4(1.0f);

	glUniformMatrix4fv(
		currentModelLoc,//locatia variabilei uniforme din programul shader
		1,//trimitem o singura matrice
		GL_FALSE,//datele sunt interpretate fara transpunere
		glm::value_ptr(model)//pointer-ul catre valorile matricei
	);

	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	casaStatica.Draw(shader);

	//Usa si msnerul se rotesc impreuna in jurul balamalelor
	//model = T(pivot) * R(unghi) * T(-pivot)
	model = glm::mat4(1.0f);

	model = glm::translate(model, doorPivot);

	model = glm::rotate(
		model,
		glm::radians(doorAngle),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	model = glm::translate(model, -doorPivot);

	glUniformMatrix4fv(
		currentModelLoc,
		1,
		GL_FALSE,
		glm::value_ptr(model)
	);

	//Actualizam si transformarea normalelor, pt ca iluminarea sa urmareasca orientarea obiectului
	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	usaIntrare.Draw(shader);

	// Poarta se roteste in jurul pivotului sau
	model = glm::mat4(1.0f);

	model = glm::translate(model, gatePivot);

	model = glm::rotate(
		model,
		glm::radians(gateAngle * gateRotationSign),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	model = glm::translate(model, -gatePivot);

	glUniformMatrix4fv(
		currentModelLoc,
		1,
		GL_FALSE,
		glm::value_ptr(model)
	);

	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	poarta.Draw(shader);

	// Corpul fix al patefonului
	model = glm::mat4(1.0f);

	glUniformMatrix4fv(
		currentModelLoc,
		1,
		GL_FALSE,
		glm::value_ptr(model)
	);

	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	patefonCorp.Draw(shader);

	// Discul se roteste in jurul centrului sau
	model = glm::mat4(1.0f);

	model = glm::translate(model, recordPivot);

	model = glm::rotate(
		model,
		glm::radians(recordAngle),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	model = glm::translate(model, -recordPivot);

	glUniformMatrix4fv(
		currentModelLoc,
		1,
		GL_FALSE,
		glm::value_ptr(model)
	);

	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	patefonDisc.Draw(shader);

	//Teren si vegetatie
	// Teren comun, pietre si vegetatie exportate din scena amenajata
	model = glm::mat4(1.0f); // Coordonatele sunt deja incluse in OBJ

	glUniformMatrix4fv(
		currentModelLoc,
		1,
		GL_FALSE,
		glm::value_ptr(model)
	);

	if (!depthPass) {
		normalMatrix = glm::mat3(
			glm::inverseTranspose(view * model)
		);

		glUniformMatrix3fv(
			currentNormalLoc,
			1,
			GL_FALSE,
			glm::value_ptr(normalMatrix)
		);
	}

	valleyTeren.Draw(shader);
	valleyPietre.Draw(shader);
	valleyCopaciFaraFrunze.Draw(shader);
	// Frunzele si iarba sunt suprafete subtiri,
	// vizibile din ambele parti
	glDisable(GL_CULL_FACE);

	valleyCopaciCuFrunze.Draw(shader);
	valleyIarba.Draw(shader);

	glEnable(GL_CULL_FACE);
}

//Trimitem parametrii uniform pentru ceata la shadere 
void sendFogUniforms(gps::Shader shader)
{
	shader.useShaderProgram();

	glUniform1i(
		glGetUniformLocation(shader.shaderProgram, "fogEnabled"),
		fogEnabled
	);

	glUniform1f(
		glGetUniformLocation(shader.shaderProgram, "fogDensity"),
		fogDensity
	);

	glUniform3fv(
		glGetUniformLocation(shader.shaderProgram, "fogColor"),
		1,
		glm::value_ptr(fogColor)
	);
}

void drawWater()
{
	waterShader.useShaderProgram();
	sendFogUniforms(waterShader);

	// Modelul are deja coordonatele exportate din Blender
	glm::mat4 waterModel(1.0f);

	glUniformMatrix4fv(
		glGetUniformLocation(waterShader.shaderProgram, "model"),
		1, GL_FALSE, glm::value_ptr(waterModel)
	);

	glUniformMatrix4fv(
		glGetUniformLocation(waterShader.shaderProgram, "view"),
		1, GL_FALSE, glm::value_ptr(view)
	);

	glUniformMatrix4fv(
		glGetUniformLocation(waterShader.shaderProgram, "projection"),
		1, GL_FALSE, glm::value_ptr(projection)
	);

	glUniform3f(
		glGetUniformLocation(waterShader.shaderProgram, "waterColor"),
		0.08f, 0.30f, 0.38f
	);

	glUniform1f(
		glGetUniformLocation(waterShader.shaderProgram, "waterOpacity"),
		0.45f
	);

	//Realizam reflexia skybox-ului
	glm::vec3 cameraPosition = myCamera.getPosition();

	glUniform3fv(
		glGetUniformLocation(
			waterShader.shaderProgram,
			"cameraPosition"
		),
		1,
		glm::value_ptr(cameraPosition)
	);

	glUniform1f(
		glGetUniformLocation(
			waterShader.shaderProgram,
			"reflectionStrength"
		),
		0.55f
	);

	// Unitatea 4 este separata de texturile modelelor
	// si de shadow map-ul de pe unitatea 3
	glActiveTexture(GL_TEXTURE4);

	glBindTexture(
		GL_TEXTURE_CUBE_MAP,
		mySkyBox.GetTextureId()
	);

	glUniform1i(
		glGetUniformLocation(
			waterShader.shaderProgram,
			"skybox"
		),
		4
	);

	//activam amestecarea culorii apei cu imaginea deja desenata
	glEnable(GL_BLEND);
	//folosim alfa drept pondere pentru amestec
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	//apa nu va scrie in depth buffer, dar testarea adancimii ramane activa pentru celelalte obiecte
	glDepthMask(GL_FALSE);

	//suprafata poate fi vazuta de pe ambele parti
	glDisable(GL_CULL_FACE);

	valleyApa.Draw(waterShader);

	//eliberam legatura dupa desenare
	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	glActiveTexture(GL_TEXTURE0);

	glEnable(GL_CULL_FACE);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void drawGlass()
{
	glassShader.useShaderProgram();
	sendFogUniforms(glassShader);

	// Casa foloseste coordonatele mondiale exportate.
	glm::mat4 glassModel(1.0f);

	glUniformMatrix4fv(
		glGetUniformLocation(glassShader.shaderProgram, "model"),
		1, GL_FALSE, glm::value_ptr(glassModel)
	);

	glUniformMatrix4fv(
		glGetUniformLocation(glassShader.shaderProgram, "view"),
		1, GL_FALSE, glm::value_ptr(view)
	);

	glUniformMatrix4fv(
		glGetUniformLocation(glassShader.shaderProgram, "projection"),
		1, GL_FALSE, glm::value_ptr(projection)
	);

	glUniform3f(
		glGetUniformLocation(glassShader.shaderProgram, "glassColor"),
		0.65f, 0.80f, 0.85f
	);

	glUniform1f(
		glGetUniformLocation(glassShader.shaderProgram, "glassOpacity"),
		0.30f
	);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//Testarea adancimii ramane activa, dar depth buffer-ul nu se actualizeaza
	//Depth testing -> verificam daca fragmentul nu e ascuns de o alta suprafata -> activ
	//Depth writing -> memorarea adancimii fragmentului acceptat -> oprit
	glDepthMask(GL_FALSE);

	//Vedem geamul din interior si din exterior
	glDisable(GL_CULL_FACE);

	casaStatica.DrawGlass(glassShader, glassModel, view);

	glEnable(GL_CULL_FACE);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void drawRain()
{
	if (!rainEnabled || rainDrops.empty()) {
		return;
	}

	struct RainSegment {
		glm::vec3 bottom;
		glm::vec3 top;
		float depth;
	};

	std::vector<RainSegment> segments;
	segments.reserve(rainDrops.size());

	for (const auto& drop : rainDrops) {
		glm::vec3 bottom = drop.position;

		glm::vec3 top = bottom
			+ glm::vec3(0.0f, drop.length, 0.0f);

		glm::vec3 center = (bottom + top) * 0.5f;

		float depth =
			(view * glm::vec4(center, 1.0f)).z;

		segments.push_back({ bottom, top, depth });
	}

	//Mai indepartat spre mai apropiat
	std::stable_sort(
		segments.begin(),
		segments.end(),
		[](const RainSegment& a, const RainSegment& b) {
			return a.depth < b.depth;
		}
	);

	std::vector<float> vertices;
	vertices.reserve(segments.size() * 6);

	for (const auto& segment : segments) {
		vertices.push_back(segment.bottom.x);
		vertices.push_back(segment.bottom.y);
		vertices.push_back(segment.bottom.z);

		vertices.push_back(segment.top.x);
		vertices.push_back(segment.top.y);
		vertices.push_back(segment.top.z);
	}

	rainShader.useShaderProgram();
	sendFogUniforms(rainShader);

	glUniformMatrix4fv(
		glGetUniformLocation(rainShader.shaderProgram, "view"),
		1, GL_FALSE, glm::value_ptr(view)
	);

	glUniformMatrix4fv(
		glGetUniformLocation(rainShader.shaderProgram, "projection"),
		1, GL_FALSE, glm::value_ptr(projection)
	);

	glBindBuffer(GL_ARRAY_BUFFER, rainVBO);

	//Actualizam datele transferate
	glBufferSubData(
		GL_ARRAY_BUFFER,
		0,
		vertices.size() * sizeof(float),
		vertices.data()
	);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glDepthMask(GL_FALSE);

	glLineWidth(1.0f);

	glBindVertexArray(rainVAO);

	glDrawArrays(
		GL_LINES,//interpreteaza fiecare pereche de vf ca fragment
		0,
		static_cast<GLsizei>(vertices.size() / 3)//componente float / 3 coordonate -> nr . de varfuri
	);

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void renderScene() {
	//Redimensionarea actualizeaza si perspectiva
	if (retina_width <= 0 || retina_height <= 0) {
		return;
	}

	// Umbrele se calculeaza mereu din suprafete pline
	// Afisarea hartii de adancime va folosi acest mod
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	// depth maps creation pass
	// Render the scene from the light's perspective
	depthMapShader.useShaderProgram();

	glm::mat4 lightSpaceTrMatrix = computeLightSpaceTrMatrix();

	glUniformMatrix4fv(
		glGetUniformLocation(
			depthMapShader.shaderProgram,
			"lightSpaceTrMatrix"
		),
		1,
		GL_FALSE,
		glm::value_ptr(lightSpaceTrMatrix)
	);
	//Adaptam viewport-ul la dimensiunea hartii
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	//Selectam framebuffer-ul propriu
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	//Curatam adancimile cadrului anterior
	glClear(GL_DEPTH_BUFFER_BIT);
	//Desenam obiectele cu shader-ul de adancime
	drawObjects(depthMapShader, true);
	//Revenim la framebuffer-ul ferestrei
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	// render depth map on screen - toggled with the M key

	if (showDepthMap) {
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT);

		screenQuadShader.useShaderProgram();

		//bind the depth map
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);

		glDisable(GL_DEPTH_TEST);
		screenQuad.DrawGeometry(screenQuadShader);
		glEnable(GL_DEPTH_TEST);
	}
	else {

		// final scene rendering pass (with shadows)
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		myCustomShader.useShaderProgram();

		view = myCamera.getViewMatrix();
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

		//Shaderul calculeaza iluminarea in coordonatele camerei (pentru fiecare lumina)
		for (int i = 0; i < POINT_LIGHT_COUNT; i++) {
			//w=1 fiindca transformam un punct, translatia camerei conteaza
			glm::vec3 positionEye = glm::vec3(
				view * glm::vec4(pointLights[i].position, 1.0f)
			);

			std::string index = "[" + std::to_string(i) + "]";

			std::string positionName = "pointLightPositionEye" + index;
			std::string colorName = "pointLightColor" + index;
			std::string enabledName = "pointLightOn" + index;

			glUniform3fv(
				glGetUniformLocation(
					myCustomShader.shaderProgram,
					positionName.c_str()
				),
				1,
				glm::value_ptr(positionEye)
			);

			glUniform3fv(
				glGetUniformLocation(
					myCustomShader.shaderProgram,
					colorName.c_str()
				),
				1,
				glm::value_ptr(pointLights[i].color)
			);

			glUniform1i(
				glGetUniformLocation(
					myCustomShader.shaderProgram,
					enabledName.c_str()
				),
				pointLights[i].enabled ? 1 : 0
			);
		}
				
		lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
		//rotim directia, o exprimam in sistemul camerei, unde efectuam iluminarea si o trimitem shaderului
		glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

		//bind the shadow map
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

		glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"),
			1,
			GL_FALSE,
			glm::value_ptr(computeLightSpaceTrMatrix()));

		// Vrem ca modul ales (solid, wireframe sau punctiform) sa se aplica doar scenei vizibile
		glPolygonMode(GL_FRONT_AND_BACK, renderMode);
		glPointSize(3.0f);

		//Pregatim desenarea cetii, transmitand parametrii din shaderul de fragmente
		sendFogUniforms(myCustomShader);

		drawObjects(myCustomShader, false);

		//Indicatorul luminii este o sfera plina
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		
		//draw the visible Sun
		lightShader.useShaderProgram();

		glUniformMatrix4fv(
			glGetUniformLocation(lightShader.shaderProgram, "view"),
			1,
			GL_FALSE,
			glm::value_ptr(view)
		);

		// Aceeasi directie rotita folosita pentru iluminare
		glm::vec3 sunDirection = glm::normalize(
			glm::vec3(lightRotation * glm::vec4(lightDir, 0.0f))
		);

		glm::vec3 sceneCenter(0.0f, 3.0f, 0.0f);
		glm::vec3 sunPosition = sceneCenter + sunDirection * 40.0f;

		model = glm::translate(glm::mat4(1.0f), sunPosition);
		model = glm::scale(model, glm::vec3(1.5f));

		glUniformMatrix4fv(
			glGetUniformLocation(lightShader.shaderProgram, "model"),
			1,
			GL_FALSE,
			glm::value_ptr(model)
		);

		sunSphere.Draw(lightShader);

        //Ultimul desen din trecerea normala; nu intra in shadow map
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        mySkyBox.Draw(skyboxShader, view, projection);

		//Apa
		drawWater();

		//Geamurile
		drawGlass();

		//Ploaia
		drawRain();
	}
}

void cleanup()
{
	//Eliberam sunetul inaintea motorului audio
	if (recordMusicReady) {
		ma_sound_uninit(&recordMusic);
		recordMusicReady = false;
	}

	if (audioEngineReady) {
		ma_engine_uninit(&audioEngine);
		audioEngineReady = false;
	}

	//Eliberam modelele cat timp contextul OpenGL exista
	casaStatica.Cleanup();
	usaIntrare.Cleanup();
	poarta.Cleanup();

	patefonCorp.Cleanup();
	patefonDisc.Cleanup();

	sunSphere.Cleanup();
	screenQuad.Cleanup();

	valleyTeren.Cleanup();
	valleyPietre.Cleanup();
	valleyCopaciFaraFrunze.Cleanup();
	valleyCopaciCuFrunze.Cleanup();
	valleyIarba.Cleanup();
	valleyApa.Cleanup();

	//Skybox-ul isi gestioneaza separat resursele
	mySkyBox.Cleanup();

	//Bufferele sistemului de particule
	glDeleteBuffers(1, &rainVBO);
	glDeleteVertexArrays(1, &rainVAO);

	rainVBO = 0;
	rainVAO = 0;

	//Resursele pentru shadow mapping
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glDeleteFramebuffers(1, &shadowMapFBO);
	glDeleteTextures(1, &depthMapTexture);

	shadowMapFBO = 0;
	depthMapTexture = 0;

	//Programele shader
	glUseProgram(0);

	glDeleteProgram(myCustomShader.shaderProgram);
	glDeleteProgram(lightShader.shaderProgram);
	glDeleteProgram(screenQuadShader.shaderProgram);
	glDeleteProgram(depthMapShader.shaderProgram);
	glDeleteProgram(skyboxShader.shaderProgram);
	glDeleteProgram(waterShader.shaderProgram);
	glDeleteProgram(glassShader.shaderProgram);
	glDeleteProgram(rainShader.shaderProgram);

	myCustomShader.shaderProgram = 0;
	lightShader.shaderProgram = 0;
	screenQuadShader.shaderProgram = 0;
	depthMapShader.shaderProgram = 0;
	skyboxShader.shaderProgram = 0;
	waterShader.shaderProgram = 0;
	glassShader.shaderProgram = 0;
	rainShader.shaderProgram = 0;

	//Abia acum distrugem contextul si inchidem GLFW
	glfwDestroyWindow(glWindow);
	glWindow = nullptr;

	glfwTerminate();
}

//Redarea piesei in loop la volum constant
void initAudio()
{
	ma_result result = ma_engine_init(nullptr, &audioEngine);

	if (result != MA_SUCCESS) {
		std::cerr << "Nu s-a putut initializa sistemul audio: "
			<< result << std::endl;
		return;
	}

	audioEngineReady = true;

	result = ma_sound_init_from_file(
		&audioEngine,
		"audio/patefon.mp3",
		MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION,
		nullptr,
		nullptr,
		&recordMusic
	);

	if (result != MA_SUCCESS) {
		std::cerr << "Nu s-a putut incarca audio/patefon.mp3: "
			<< result << std::endl;
		return;
	}

	recordMusicReady = true;

	ma_sound_set_volume(&recordMusic, 0.35f);
	ma_sound_set_looping(&recordMusic, MA_TRUE);
}

void initRainBuffers()
{
	glGenVertexArrays(1, &rainVAO);
	glGenBuffers(1, &rainVBO);

	glBindVertexArray(rainVAO);
	glBindBuffer(GL_ARRAY_BUFFER, rainVBO);

	glBufferData(
		GL_ARRAY_BUFFER,
		RAIN_DROP_COUNT * 2 * 3 * sizeof(float),//nr_picaturi*nr_vf*nr_coord_vf*seizeof(float)
		nullptr,
		GL_DYNAMIC_DRAW
	);

	glEnableVertexAttribArray(0);

	glVertexAttribPointer(
		0,//locatia 0
		3,//3 atribute pt fiecare pozitie
		GL_FLOAT,//de tip float
		GL_FALSE,//pozitii consecutive
		3 * sizeof(float),
		nullptr//incepem de la deplasamentul 0
	);

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

int main(int argc, const char * argv[]) {

	if (!initOpenGLWindow()) {
		glfwTerminate();
		return 1;
	}

	initOpenGLState();
	initObjects();
    initSkybox();
	initShaders();
	initUniforms();
	initFBO();
	initAudio();
	initRain();
	initRainBuffers();

	glCheckError();
	
	//pozitie corecta la deschiderea aplicatiei
	syncManualCameraAngles();

	//cat timp nu am inchis fereastra
	while (!glfwWindowShouldClose(glWindow)) {
		processMovement();//actualizeaza miscarea si interactiunile
		renderScene();//emite comenzile de desenare pentru cadrul curent

		glfwPollEvents();//proceseaza evenimentele si poate apela callback-rile
		glfwSwapBuffers(glWindow);//prezinta cadrul din bufferul din spate
		//ordinea aceasta -> evenimentele procesate la final pot influenta urmatorul cadru
	}

	cleanup();

	return 0;
}

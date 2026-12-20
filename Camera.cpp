#include "Camera.hpp"

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;
        
    }

    
   //return the view matrix, using the glm::lookAt() function
   //Matricea view aplica transformarea inversa pozitionarii camerei
    glm::mat4 Camera::getViewMatrix() {

        return glm::lookAt(cameraPosition, cameraTarget, cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed)
    {
        //normalizarea -> pastreaza directia si aduce lungimea la 1

        //Nu vrem ca distanta pana la punctul urmarit sa influenteze deplasarea
        //de aceea, normalizam vectorul (va depinde de viteza)
        cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        //Produsul vectorial construieste directia spre dreapta
        //OBS! Chiar daca ambii vectori sunt unitari, produsul lor vectorial nu e mereu unitar (depinde si de sinus)
        cameraRightDirection = glm::normalize(
            glm::cross(cameraFrontDirection, cameraUpDirection)
        );

        glm::vec3 displacement(0.0f);

        switch (direction) {
        case MOVE_FORWARD:
            displacement = speed * cameraFrontDirection;
            break;

        case MOVE_BACKWARD:
            displacement = -speed * cameraFrontDirection;
            break;

        case MOVE_RIGHT:
            displacement = speed * cameraRightDirection;
            break;

        case MOVE_LEFT:
            displacement = -speed * cameraRightDirection;
            break;
        }

        //Mutam atat camera, cat si punctul urmarit, cu aceeasi deplasare
        //Doar asa orientarea se pastreaza, altfel camera si-ar schimba directia in timpul deplasarii
        cameraPosition += displacement;
        cameraTarget += displacement;
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        glm::vec3 direction;

        direction.x =
            cos(glm::radians(pitch)) * cos(glm::radians(yaw));

        direction.y = sin(glm::radians(pitch));

        direction.z =
            cos(glm::radians(pitch)) * sin(glm::radians(yaw));

        cameraFrontDirection = glm::normalize(direction);
        //Pozitia camerei ramane aceeasi, dar se schimba punctul urmarit, adica orientarea
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    //returnam pozitia camerei
    glm::vec3 Camera::getPosition() const {
        return cameraPosition;
    }

    //Pozitionarea camerei + orientarea privirii
    void Camera::setPose(glm::vec3 position, glm::vec3 target) {
        //contruim directia de la noua pozitie catre noul punct urmarit
        glm::vec3 direction = target - position;
        //daca patratul lungimi e foarte mic (pozitia si punctul sunt super apropiate sau identice), respingem pozitionarea
        if (glm::dot(direction, direction) < 0.000001f) {
            return;
        }

        //salvam noile valori in campurile obiectului Camera
        cameraPosition = position;
        cameraTarget = target;
        cameraFrontDirection = glm::normalize(direction);
        cameraRightDirection = glm::normalize(
            glm::cross(cameraFrontDirection, cameraUpDirection)
        );
    }

    glm::vec3 Camera::getDirection() const {
        return glm::normalize(cameraTarget - cameraPosition);
    }

    /*Retinem:diferenta dintre move si setPose :
    * move: aplica o deplasare si pastreaza orientarea
    * setPose: stabileste direct o pozitie si un punct urmarit (la reluarea turului automat)
    */
}

#include "camera.hpp"

#include <cmath>

#include "gv_time.hpp"

namespace gv = GVIS;

Camera::Camera(
    float fov
    ,   float aspectRatio        
    ,   float nearPlane        
    ,   float farPlane        
)
    :   position{ glm::vec3(0, 2, 10) }
    ,   fov{ fov } 
    ,   aspectRatio{ aspectRatio } 
    ,   nearPlane{ nearPlane } 
    ,   farPlane{ farPlane } 
{ }

const glm::mat4 Camera::getProjection() const {
    glm::mat4 Projection = 
        glm::perspective(glm::radians(this->fov), this->aspectRatio, nearPlane, farPlane);
    Projection[1][1] *= -1;
    return Projection;
}

const glm::mat4 Camera::getView() const {
    return glm::lookAt(position, position + front(), worldUp);
}

const glm::vec3 Camera::front() const {
    return glm::normalize(glm::vec3(
            cos(glm::radians(pitch)) * sin(glm::radians(yaw))  
        ,   sin(glm::radians(pitch))
        ,   cos(glm::radians(pitch)) * cos(glm::radians(yaw))  
    ));
}

void Camera::cursorCallback(glm::vec2 mouse){
    if (firstMouse) { lastCursorPos = mouse; firstMouse = false; }
    this->yaw += (this->lastCursorPos.x - mouse.x) * mouseSpeed;
    this->pitch += 
        glm::clamp((this->lastCursorPos.y - mouse.y) * mouseSpeed, -89.0f, 89.0f);
    this->lastCursorPos = mouse;
}

void Camera::keyboardCallback(Direction direction){
    auto time = gv::Time::DeltaTime(); 
    auto frontV = this->front();
    auto rightV = glm::cross(frontV, worldUp);
    
    switch(direction) {  
        case Direction::FORWARD:   accelVec += frontV * movementSpeed; break;   
        case Direction::BACKWARD:  accelVec -= frontV * movementSpeed; break;   
        case Direction::UP:        accelVec += worldUp * movementSpeed; break;   
        case Direction::DOWN:      accelVec -= worldUp * movementSpeed; break;   
        case Direction::RIGHT:     accelVec += rightV * movementSpeed; break;   
        case Direction::LEFT:      accelVec -= rightV * movementSpeed; break;   
        default: break; 
    }

    position += (accelVec * time);
    accelVec = glm::vec3{ 0.0f };
}

void Camera::zoomCallback(float yoff){
    this->position += front() * yoff * scrollSpeed;
}



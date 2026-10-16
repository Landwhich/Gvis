#pragma once

#define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
// #define GLM_ENABLE_EXPERIMENTAL
// #include <glm/gtx/hash.hpp>

class Camera {
    // view
    bool firstMouse{true};
    double pitch{0.0f}; 
    double yaw{180.0f};
    glm::vec3 position;
    glm::vec3 worldUp{ 0, 1, 0 };
    glm::vec3 accelVec{ 0 };
    glm::vec2 lastCursorPos{ 0, 0 };
    // Perspective
    float fov; 
    float aspectRatio; 
    float nearPlane; 
    float farPlane; 

  public: 
    enum class Direction{
        FORWARD,
        BACKWARD,
        UP,
        DOWN,
        LEFT,
        RIGHT,
    };
    float scrollSpeed = 0.1f;
    float movementSpeed = 0.25f;
    float mouseSpeed = 0.1f;

    Camera(
        float fov
        ,   float aspectRatio        
        ,   float nearPlane        
        ,   float farPlane        
    ); 

    const glm::mat4 getView() const;
    const glm::mat4 getProjection() const;
    const glm::vec3 front() const; 
        
    void cursorCallback(glm::vec2 mouse);
    void keyboardCallback(Direction direction);
    void zoomCallback(float yoff);
};

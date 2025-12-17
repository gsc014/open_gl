#ifndef CAMERA_H
#define CAMERA_H

#include <cglm/cglm.h>
#include <stdbool.h>

typedef struct {
    vec3 position;
    vec3 front;
    vec3 up;
    vec3 right;
    vec3 worldUp;
    
    float yaw;
    float pitch;
    
    float movementSpeed;
    float mouseSensitivity;
} Camera_t;

// Initialize camera
void initCamera(Camera_t* camera);

// Get view matrix
void getViewMatrix(Camera_t* camera, mat4 dest);

// Update camera vectors
void updateCameraVectors(Camera_t* camera);

// Camera_t movement functions
void moveCameraForward(Camera_t* camera, float deltaTime);
void moveCameraBackward(Camera_t* camera, float deltaTime);
void moveCameraLeft(Camera_t* camera, float deltaTime);
void moveCameraRight(Camera_t* camera, float deltaTime);
void moveCameraUp(Camera_t* camera, float deltaTime);
void moveCameraDown(Camera_t* camera, float deltaTime);

// Process mouse movement
void processMouseMovement(Camera_t* camera, float xoffset, float yoffset);

#endif

#include "../include/camera.h"
#include <math.h>

#define DEFAULT_YAW -90.0f
#define DEFAULT_PITCH 0.0f
#define DEFAULT_SPEED 10.0f
#define DEFAULT_SENSITIVITY 0.1f

void initCamera(Camera_t* camera) {
    glm_vec3_copy((vec3){0.0f, 0.0f, 3.0f}, camera->position);
    glm_vec3_copy((vec3){0.0f, 0.0f, -1.0f}, camera->front);
    glm_vec3_copy((vec3){0.0f, 1.0f, 0.0f}, camera->worldUp);
    
    camera->yaw = DEFAULT_YAW;
    camera->pitch = DEFAULT_PITCH;
    camera->movementSpeed = DEFAULT_SPEED;
    camera->mouseSensitivity = DEFAULT_SENSITIVITY;
    
    updateCameraVectors(camera);
}

void updateCameraVectors(Camera_t* camera) {
    vec3 front;
    front[0] = cosf(glm_rad(camera->yaw)) * cosf(glm_rad(camera->pitch));
    front[1] = sinf(glm_rad(camera->pitch));
    front[2] = sinf(glm_rad(camera->yaw)) * cosf(glm_rad(camera->pitch));
    
    glm_normalize_to(front, camera->front);
    
    vec3 right;
    glm_cross(camera->front, camera->worldUp, right);
    glm_normalize_to(right, camera->right);
    
    vec3 up;
    glm_cross(camera->right, camera->front, up);
    glm_normalize_to(up, camera->up);
}

void getViewMatrix(Camera_t* camera, mat4 dest) {
    vec3 center;
    glm_vec3_add(camera->position, camera->front, center);
    glm_lookat(camera->position, center, camera->up, dest);
}

void moveCameraForward(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->front, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_add(camera->position, velocity, camera->position);
}

void moveCameraBackward(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->front, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_sub(camera->position, velocity, camera->position);
}

void moveCameraLeft(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->right, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_sub(camera->position, velocity, camera->position);
}

void moveCameraRight(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->right, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_add(camera->position, velocity, camera->position);
}

void moveCameraUp(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->worldUp, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_add(camera->position, velocity, camera->position);
}

void moveCameraDown(Camera_t* camera, float deltaTime) {
    vec3 velocity;
    glm_vec3_scale(camera->worldUp, camera->movementSpeed * deltaTime, velocity);
    glm_vec3_sub(camera->position, velocity, camera->position);
}

void processMouseMovement(Camera_t* camera, float xoffset, float yoffset) {
    xoffset *= camera->mouseSensitivity;
    yoffset *= camera->mouseSensitivity;
    
    camera->yaw += xoffset;
    camera->pitch += yoffset;
    
    // Constrain pitch
    if (camera->pitch > 89.0f)
        camera->pitch = 89.0f;
    if (camera->pitch < -89.0f)
        camera->pitch = -89.0f;
    
    updateCameraVectors(camera);
}

#include "../include/input.h"
#include "../include/camera.h"
#include <SDL2/SDL.h>

void handleInput(Camera_t* camera, float deltaTime) {
    const Uint8* state = SDL_GetKeyboardState(NULL);
    
    if (state[SDL_SCANCODE_W]) {
        moveCameraForward(camera, deltaTime);
    }
    if (state[SDL_SCANCODE_S]) {
        moveCameraBackward(camera, deltaTime);
    }
    if (state[SDL_SCANCODE_A]) {
        moveCameraLeft(camera, deltaTime);
    }
    if (state[SDL_SCANCODE_D]) {
        moveCameraRight(camera, deltaTime);
    }
    if (state[SDL_SCANCODE_SPACE]) {
        moveCameraUp(camera, deltaTime);
    }
    if (state[SDL_SCANCODE_LSHIFT]) {
        moveCameraDown(camera, deltaTime);
    }
}
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <SDL2/SDL_opengl.h>
#include "../include/shader.h"
#include "../include/camera.h"
#include "../include/input.h"
#include "../include/perlin.h"
#include "../include/chunk.h"
#include "../include/threadpool.h"

#include <time.h>

#define PI 3.14159265358979323846
// Window dimensions
#define WINDOW_WIDTH 1500
#define WINDOW_HEIGHT 900

#define MAX_VERTICES 100
#define MAX_GRASS_BLADES 1000000

Grass_t grass_instances[MAX_GRASS_BLADES];

// High detail grass (7 vertices)
float grassBladeHigh[] = {
    -0.02f, 0.0f, 0.0f,   0.0f, 0.5f, 1.0f,
     0.02f, 0.0f, 0.0f,   0.0f, 0.5f, 1.0f,
    -0.015f, 0.1f, 0.0f,  0.0f, 0.6f, 1.0f,
     0.015f, 0.1f, 0.0f,  0.0f, 0.6f, 1.0f,
    -0.01f, 0.15f, 0.0f,  0.1f, 0.8f, 1.1f,
     0.01f, 0.15f, 0.0f,  0.1f, 0.8f, 1.1f,
     0.0f, 0.2f, 0.0f,    0.3f, 1.0f, 1.3f,
};

// Low detail grass (3 vertices - simple triangle)
float grassBladeLow[] = {
    -0.02f, 0.0f, 0.0f,  1.0f, 0.5f, 0.0f,  // Left bottom
     0.02f, 0.0f, 0.0f,  1.0f, 0.5f, 0.0f,  // Right bottom
     0.0f,  0.2f, 0.0f,  1.3f, 1.0f, 0.3f,  // Top
};

int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    // Set OpenGL attributes
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "OpenGL Cube",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Create OpenGL context
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        fprintf(stderr, "OpenGL context creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    GLenum glewError = glewInit();
    if (glewError != GLEW_OK) {
        fprintf(stderr, "GLEW initialization failed: %s\n", glewGetErrorString(glewError));
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    // Create and compile shader programs
    GLuint groundShaderProgram = createShaderProgram("shaders/vertex.glsl", "shaders/fragment.glsl");
    GLuint grassShaderProgram = createShaderProgram("shaders/grass_vertex.glsl", "shaders/grass_fragment.glsl");
    
    if (groundShaderProgram == 0 || grassShaderProgram == 0) {
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    initPerlin();

    int num_chunks = 5000; // so 5x5 grid
    Chunk_info_t chunk_info = init_chunks(num_chunks);
    
    // Create VAO, VBO, and EBO
    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    // Create grass VAO and buffers
    GLuint grassVAO_High, grassVBO_High, grassInstanceVBO_High;
    GLuint grassVAO_Low, grassVBO_Low, grassInstanceVBO_Low;
    glGenVertexArrays(1, &grassVAO_High);
    glGenBuffers(1, &grassVBO_High);
    glGenBuffers(1, &grassInstanceVBO_High);
    glGenVertexArrays(1, &grassVAO_Low);
    glGenBuffers(1, &grassVBO_Low);
    glGenBuffers(1, &grassInstanceVBO_Low);

    glBindVertexArray(VAO);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    glBindVertexArray(grassVAO_High);

    // Upload the base grass blade mesh
    glBindBuffer(GL_ARRAY_BUFFER, grassVBO_High);
    glBufferData(GL_ARRAY_BUFFER, sizeof(grassBladeHigh), grassBladeHigh, GL_STATIC_DRAW);

    // Position attribute (location 0) - from the base mesh
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute (location 1) - from the base mesh
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Upload instance data (positions + rotations)
    glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO_High);
    glBufferData(GL_ARRAY_BUFFER, sizeof(grass_instances), grass_instances, GL_STATIC_DRAW);

    // Instance position (location 2) - x, y, z per instance
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)0);
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);  // <-- KEY: advance once per instance, not per vertex!

    // Instance rotation (location 3) - rotation per instance
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);  // <-- KEY: advance once per instance!

    glBindVertexArray(0);

    glBindVertexArray(grassVAO_Low);

    // Upload the base grass blade mesh
    glBindBuffer(GL_ARRAY_BUFFER, grassVBO_Low);
    glBufferData(GL_ARRAY_BUFFER, sizeof(grassBladeLow), grassBladeLow, GL_STATIC_DRAW);

    // Position attribute (location 0) - from the base mesh
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute (location 1) - from the base mesh
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Upload instance data (positions + rotations)
    glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO_Low);
    glBufferData(GL_ARRAY_BUFFER, sizeof(grass_instances), grass_instances, GL_STATIC_DRAW);

    // Instance position (location 2) - x, y, z per instance
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)0);
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);  // <-- KEY: advance once per instance, not per vertex!

    // Instance rotation (location 3) - rotation per instance
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);  // <-- KEY: advance once per instance!

    glBindVertexArray(0);

    // Initialize camera
    Camera_t camera;
    initCamera(&camera);
    float noiseScale = 0.05f;
    float heightScale = 10.0f;
    camera.position[0] = CHUNK_SIZE / 2.0f;
    camera.position[1] = octavePerlin2D(0 * noiseScale, 0 * noiseScale, 4, 0.5f) * heightScale + 1.0f;
    camera.position[2] = CHUNK_SIZE / 2.0f;

    // Add these variables before main loop:
    vec3 lastChunkUpdatePos = {0, 0, 0};
    float chunkUpdateThreshold = 8.0f; // Half a chunk size

    // Main loop variables
    bool running = true;
    SDL_Event event;
    Uint32 lastTime = SDL_GetTicks();
    float deltaTime = 0.0f;

    // FPS calculation
    int frameCount = 0;
    float fps = 0.0f;
    Uint32 fpsTimer = SDL_GetTicks();

    // Capture mouse
    SDL_SetRelativeMouseMode(SDL_TRUE);

    while (running) {
        // Calculate delta time
        Uint32 currentTime = SDL_GetTicks();
        deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        // Event handling
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
            }
            else if (event.type == SDL_MOUSEMOTION) {
                float xpos = (float)event.motion.xrel;
                float ypos = (float)event.motion.yrel;

                processMouseMovement(&camera, xpos, -ypos);
            }
        }

        // Keyboard input for camera movement
        handleInput(&camera, deltaTime);

        // Rendering
        glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Create transformations
        mat4 model, view, projection;
        glm_mat4_identity(model);
        getViewMatrix(&camera, view);
        glm_perspective(glm_rad(45.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.1f, 1000.0f, projection);

        // Only update chunks if camera moved far enough
        float cameraMoveDistSq = 
            (camera.position[0] - lastChunkUpdatePos[0]) * (camera.position[0] - lastChunkUpdatePos[0]) +
            (camera.position[2] - lastChunkUpdatePos[2]) * (camera.position[2] - lastChunkUpdatePos[2]);

        if (cameraMoveDistSq > chunkUpdateThreshold * chunkUpdateThreshold) {
            load_chunks(&chunk_info, camera.position[0], camera.position[2]);
            lastChunkUpdatePos[0] = camera.position[0];
            lastChunkUpdatePos[1] = camera.position[1];
            lastChunkUpdatePos[2] = camera.position[2];
        }

        // 1. Render TERRAIN with ground shader
        glUseProgram(groundShaderProgram);
        GLint modelLoc = glGetUniformLocation(groundShaderProgram, "model");
        GLint viewLoc = glGetUniformLocation(groundShaderProgram, "view");
        GLint projectionLoc = glGetUniformLocation(groundShaderProgram, "projection");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, (float*)model);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, (float*)view);
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, (float*)projection);

        // Render only terrain (not grass)
        render_terrain_only(&chunk_info, num_chunks);

        // 2. Render GRASS with grass shader
        glUseProgram(grassShaderProgram);
        modelLoc = glGetUniformLocation(grassShaderProgram, "model");
        viewLoc = glGetUniformLocation(grassShaderProgram, "view");
        projectionLoc = glGetUniformLocation(grassShaderProgram, "projection");
        GLint timeLoc = glGetUniformLocation(grassShaderProgram, "time");

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, (float*)model);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, (float*)view);
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, (float*)projection);
        glUniform1f(timeLoc, currentTime / 1000.0f);

        // // Render only grass
        render_grass_only(&chunk_info, num_chunks, grassVAO_High, grassVAO_Low);

        // FPS calculation
        frameCount++;
        if (currentTime - fpsTimer >= 1000) {
            fps = frameCount / ((currentTime - fpsTimer) / 1000.0f);
            
            // Update window title with FPS
            char title[64];
            snprintf(title, sizeof(title), "OpenGL - FPS: %.2f", fps);
            SDL_SetWindowTitle(window, title);
            
            frameCount = 0;
            fpsTimer = currentTime;
        }

        // Swap buffers
        SDL_GL_SwapWindow(window);
    }

    // Cleanup
    // In main(), before exit:
    for(int i = 0; i < num_chunks; i++){
        if(chunk_info.chunk_array[i].isLoaded){
            glDeleteVertexArrays(1, &chunk_info.chunk_array[i].VAO);
            glDeleteBuffers(1, &chunk_info.chunk_array[i].VBO);
            glDeleteBuffers(1, &chunk_info.chunk_array[i].EBO);
            glDeleteBuffers(1, &chunk_info.chunk_array[i].grassInstanceVBO);
        }
        // Free the pre-allocated memory
        free(chunk_info.chunk_array[i].vertices);
        free(chunk_info.chunk_array[i].indices);
        free(chunk_info.chunk_array[i].grassInstances);
    }
    free(chunk_info.chunk_array);
     // Free chunk data
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(groundShaderProgram);
    glDeleteProgram(grassShaderProgram);

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

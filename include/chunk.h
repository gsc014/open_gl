#ifndef CHUNK_H
#define CHUNK_H

#include <GL/glew.h>
#include <stdbool.h>
#include "../include/camera.h"

#define PI 3.14159265358979323846
#define CHUNK_SIZE 16

typedef struct {
    float x, y, z;
    float rotation;
} Grass_t;

typedef struct {
    int x, y, z;  // Chunk grid coordinates

    // Terrain mesh data
    float* vertices;
    unsigned int* indices;
    int vertexCount;
    int indexCount;

    // Grass data
    Grass_t* grassInstances;
    int grassCount;
    GLuint grassInstanceVBO;

    // OpenGL buffers
    GLuint VAO, VBO, EBO;

    // State flags
    bool isGenerated;
    bool isLoaded;
    
    // LOD system
    int lodLevel;              // 0 = highest detail, 3 = lowest
    int resolution;            // Actual resolution used (32, 16, 8, 4)
    int grassLODLevel;         // LOD level for grass
    float distanceFromCamera;  // For LOD calculations

} Chunk_t;

typedef struct {
    Chunk_t* chunk_array;
    int chunks_loaded;
    int total_chunks;
} Chunk_info_t;

// Chunk management functions
Chunk_info_t init_chunks(int num_chunks);
void generate_chunk(Chunk_t *chunk, int x, int z);
Chunk_t* get_chunk(Chunk_t *chunk_array, int num_chunks, int chunk_x, int chunk_z);
void load_chunks(Chunk_info_t *chunk_info, float x, float z);
void unload_chunk(Chunk_t *chunk);
void unload_chunks(Chunk_info_t *chunk_info, float x, float z);

// Rendering functions
void render_chunk_ground(Chunk_t *chunk);  // Added this
void render_chunk_grass(Chunk_t *chunk, GLuint grassVAO_High, GLuint grassVAO_Low);
void render_terrain_only(Chunk_info_t *chunk_info, int num_chunks);
void render_grass_only(Chunk_info_t *chunk_info, int num_chunks, GLuint grassVAO_High, GLuint grassVAO_Low);
void render_chunks(Chunk_info_t *chunk_info, int num_chunks, Camera_t* camera, GLuint grassVAO_High, GLuint grassVAO_Low);

// LOD functions - ADD THESE
int calculate_lod_level(float distance);
int calculate_lod_level_grass(float distance);
int get_resolution_for_lod(int lodLevel);

// Helper functions
int worldspace_x_to_chunkspace(float world_x);
int worldspace_z_to_chunkspace(float world_z);
float calculate_distance(float x1, float z1, float x2, float z2);  // Added this

// Internal generation functions
void generate_ground_for_chunk(Chunk_t *chunk, int chunk_x, int chunk_z, int resolution);
void generate_grass_for_chunk(Chunk_t *chunk, int chunk_x, int chunk_z, int grassDensity);  // Added grassDensity parameter

#endif // CHUNK_H
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <GL/glew.h>
#include "../include/chunk.h"
#include "../include/perlin.h"

void generate_ground_for_chunk(Chunk_t *chunk, int chunk_x, int chunk_z, int resolution) {
    chunk->vertexCount = 0;
    chunk->indexCount = 0;

    float step_x = CHUNK_SIZE / (float)resolution;
    float step_z = CHUNK_SIZE / (float)resolution;

    float world_start_x = chunk_x * CHUNK_SIZE;
    float world_start_z = chunk_z * CHUNK_SIZE;

    // Define colors based on LOD level
    float baseColor[4][3] = {
        {0.2f, 0.8f, 0.2f},  // LOD 0 (highest detail)
        {0.3f, 0.7f, 0.3f},  // LOD 1
        {0.4f, 0.6f, 0.4f},  // LOD 2
        {0.5f, 0.5f, 0.5f}   // LOD 3
    };
    
    // Get the color for this chunk's LOD level
    float* lodColor = baseColor[chunk->lodLevel];

    // Use fewer octaves for low-LOD chunks
    int octaves = (chunk->lodLevel == 0) ? 4 : 
                  (chunk->lodLevel == 1) ? 3 : 
                  (chunk->lodLevel == 2) ? 2 : 1;
    
    for(int i = 0; i <= resolution; i++){
        for(int j = 0; j <= resolution; j++){
            float world_x = world_start_x + (step_x * i);
            float world_z = world_start_z + (step_z * j);
            
            float noiseScale = 0.05f;
            float heightScale = 10.0f;
            float height = octavePerlin2D(world_x * noiseScale, world_z * noiseScale, octaves, 0.5f) * heightScale;

            int idx = chunk->vertexCount * 6;
            chunk->vertices[idx + 0] = world_x;

            float lodOffset = chunk->lodLevel * chunk->lodLevel * 0.5f;  // 0, 0.5, 2, 4.5
            chunk->vertices[idx + 1] = height - lodOffset;
            chunk->vertices[idx + 2] = world_z;
            
            // Apply LOD-based color with height variation
            float heightVariation = 0.5f + (height / heightScale) * 0.5f;
            chunk->vertices[idx + 3] = lodColor[0] * heightVariation;  // R
            chunk->vertices[idx + 4] = lodColor[1] * heightVariation;  // G
            chunk->vertices[idx + 5] = lodColor[2] * heightVariation;  // B
            
            chunk->vertexCount++;
        }
    }

    // Generate indices
    for (int i = 0; i < resolution; i++) {
        for (int j = 0; j < resolution; j++) {
            int topLeft = i * (resolution + 1) + j;
            int topRight = topLeft + 1;
            int bottomLeft = (i + 1) * (resolution + 1) + j;
            int bottomRight = bottomLeft + 1;
            
            chunk->indices[chunk->indexCount++] = topLeft;
            chunk->indices[chunk->indexCount++] = bottomLeft;
            chunk->indices[chunk->indexCount++] = topRight;
            
            chunk->indices[chunk->indexCount++] = topRight;
            chunk->indices[chunk->indexCount++] = bottomLeft;
            chunk->indices[chunk->indexCount++] = bottomRight;
        }
    }
}

int worldspace_x_to_chunkspace(float world_x) {
    return (int)floor(world_x / CHUNK_SIZE);
}

int worldspace_z_to_chunkspace(float world_z) {
    return (int)floor(world_z / CHUNK_SIZE);
}

void generate_grass_for_chunk(Chunk_t *chunk, int chunk_x, int chunk_z, int grassDensity) {
    // Memory already allocated - just reset counter
    chunk->grassCount = 0;
    chunk->grassLODLevel = calculate_lod_level_grass(chunk->distanceFromCamera);
    
    float worldX = chunk_x * CHUNK_SIZE;
    float worldZ = chunk_z * CHUNK_SIZE;
    
    float noiseScale = 0.05f;
    float heightScale = 10.0f;
    
    // Use the grassDensity parameter instead of hardcoded GRASS_PER_CHUNK
    for(int i = 0; i < grassDensity; i++) {
        float grassX = worldX + ((float)rand() / RAND_MAX) * CHUNK_SIZE;
        float grassZ = worldZ + ((float)rand() / RAND_MAX) * CHUNK_SIZE;
        
        float height = octavePerlin2D(grassX * noiseScale, grassZ * noiseScale, 4, 0.5f) * heightScale;
        
        // if(height > 0.0f) {
        chunk->grassInstances[chunk->grassCount].x = grassX;
        chunk->grassInstances[chunk->grassCount].y = height;
        chunk->grassInstances[chunk->grassCount].z = grassZ;
        chunk->grassInstances[chunk->grassCount].rotation = ((float)rand() / RAND_MAX) * 2.0f * PI;
        chunk->grassCount++;
        // }
    }
}

void unload_chunk(Chunk_t *chunk) {
    if (!chunk->isLoaded) return;
    
    // Delete GPU buffers
    glDeleteVertexArrays(1, &chunk->VAO);
    glDeleteBuffers(1, &chunk->VBO);
    glDeleteBuffers(1, &chunk->EBO);
    glDeleteBuffers(1, &chunk->grassInstanceVBO);  // Add this
    
    // for(int i = 0; i < chunk->vertexCount * 6; i++) {
    //     chunk->vertices[i] = 0.0f;
    // }
    // for(int i = 0; i < chunk->indexCount; i++) {
    //     chunk->indices[i] = 0;
    // }
    // for(int i = 0; i < chunk->grassCount; i++) {
    //     chunk->grassInstances[i].x = 0.0f;
    //     chunk->grassInstances[i].y = 0.0f;
    //     chunk->grassInstances[i].z = 0.0f;
    //     chunk->grassInstances[i].rotation = 0.0f;
    // }

    // Free CPU memory
    // free(chunk->vertices);
    // free(chunk->indices);
    // free(chunk->grassInstances);  // Add this
    // chunk->vertices = NULL;
    // chunk->indices = NULL;
    // chunk->grassInstances = NULL;  // Add this
    
    chunk->isGenerated = false;
    chunk->isLoaded = false;
}

void generate_chunk(Chunk_t *chunk, int x, int z) {
    int lodLevel = chunk->lodLevel;
    chunk->resolution = get_resolution_for_lod(lodLevel);
    
    // Generate ground with appropriate resolution
    generate_ground_for_chunk(chunk, x, z, chunk->resolution);
    
    // Only generate grass for close chunks (LOD 0 and 1)
    // if(lodLevel <= 1) {

    // generate_grass_for_chunk(chunk, x, z, 10000);
    // } else {
        // chunk->grassCount = 0;  // No grass for far chunks
    // }
    
    chunk->isGenerated = true;

    // Upload to GPU
    glGenVertexArrays(1, &chunk->VAO);
    glGenBuffers(1, &chunk->VBO);
    glGenBuffers(1, &chunk->EBO);
    
    glBindVertexArray(chunk->VAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, chunk->VBO);
    glBufferData(GL_ARRAY_BUFFER, chunk->vertexCount * 6 * sizeof(float), chunk->vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk->EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk->indexCount * sizeof(unsigned int), chunk->indices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
    
    // Create grass buffer if there's grass
    if(chunk->grassCount > 0) {
        glGenBuffers(1, &chunk->grassInstanceVBO);
        glBindBuffer(GL_ARRAY_BUFFER, chunk->grassInstanceVBO);
        glBufferData(GL_ARRAY_BUFFER, chunk->grassCount * sizeof(Grass_t), chunk->grassInstances, GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    
    chunk->isLoaded = true;
}

Chunk_t *get_chunk(Chunk_t *chunk_array, int num_chunks, int chunk_x, int chunk_z){
    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isGenerated && 
           chunk_array[i].x == chunk_x && 
           chunk_array[i].z == chunk_z){
            return &chunk_array[i];
        }
    }
    return NULL;
}

float calculate_distance(float x1, float z1, float x2, float z2) {
    return sqrtf((x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1));
}

void load_chunks(Chunk_info_t *chunk_info, float x, float z) {
    int chunk_x = worldspace_x_to_chunkspace(x);
    int chunk_z = worldspace_z_to_chunkspace(z);

    Chunk_t *chunk_array = chunk_info->chunk_array;
    int num_chunks = chunk_info->total_chunks;

    float load_distance = 500.0f;
    int tier = (int)ceil(load_distance / CHUNK_SIZE) + 1;

    for(int i = -tier; i <= tier; i++){
        for(int j = -tier; j <= tier; j++){
            float chunkCenterX = (chunk_x + i) * CHUNK_SIZE + CHUNK_SIZE / 2.0f;
            float chunkCenterZ = (chunk_z + j) * CHUNK_SIZE + CHUNK_SIZE / 2.0f;
            
            float dist = calculate_distance(x, z, chunkCenterX, chunkCenterZ);
            
            if(dist < load_distance){
                Chunk_t *chunk = get_chunk(chunk_array, num_chunks, chunk_x + i, chunk_z + j);
                
                if(chunk == NULL){
                    // Find empty slot
                    for(int k = 0; k < num_chunks; k++){
                        if(!chunk_array[k].isGenerated){
                            chunk_array[k].x = chunk_x + i;
                            chunk_array[k].z = chunk_z + j;
                            chunk = &chunk_array[k];
                            break;
                        }
                    }
                    
                    if(chunk != NULL){
                        // Calculate LOD based on distance
                        int lodLevel = calculate_lod_level(dist);
                        chunk->distanceFromCamera = dist;
                        chunk->lodLevel = lodLevel;
                        // int grassLodLevel = calculate_lod_level_grass(dist);
                        generate_chunk(chunk, chunk_x + i, chunk_z + j);
                        chunk_info->chunks_loaded++;
                    }
                } else {
                    // Chunk exists - check if we need to update its LOD
                    int newLodLevel = calculate_lod_level(dist);
                    if(newLodLevel != chunk->lodLevel) {
                        // Regenerate chunk with new LOD
                        unload_chunk(chunk);
                        chunk->lodLevel = newLodLevel;
                        generate_chunk(chunk, chunk->x, chunk->z);
                    }
                }
            }
        }
    }
    
    // Unload distant chunks
    float unload_distance = load_distance + 64.0f;
    
    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isGenerated){
            float chunkCenterX = chunk_array[i].x * CHUNK_SIZE + CHUNK_SIZE / 2.0f;
            float chunkCenterZ = chunk_array[i].z * CHUNK_SIZE + CHUNK_SIZE / 2.0f;
            float dist = calculate_distance(x, z, chunkCenterX, chunkCenterZ);
            
            if(dist > unload_distance){
                unload_chunk(&chunk_array[i]);
                chunk_info->chunks_loaded--;
            }
        }
    }
}

void unload_chunk_far_away(Chunk_info_t *chunk_info, float x, float z) {
    int chunk_x = worldspace_x_to_chunkspace(x);
    int chunk_z = worldspace_z_to_chunkspace(z);

    Chunk_t *chunk_array = chunk_info->chunk_array;
    int num_chunks = chunk_info->total_chunks;

    float unload_distance = 250.0f;

    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isGenerated){
            float dist = calculate_distance(x, z, (chunk_array[i].x) * CHUNK_SIZE + CHUNK_SIZE / 2.0f, (chunk_array[i].z) * CHUNK_SIZE + CHUNK_SIZE / 2.0f);
            if(dist > unload_distance){
                unload_chunk(&chunk_array[i]);
                chunk_info->chunks_loaded--;
            }
        }
    }
}

void unload_chunks(Chunk_info_t *chunk_info, float x, float z) {
    int chunk_x = worldspace_x_to_chunkspace(x);
    int chunk_z = worldspace_z_to_chunkspace(z);

    Chunk_t *chunk_array = chunk_info->chunk_array;
    int num_chunks = chunk_info->total_chunks;

    float unload_distance = 100.0f;

    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isGenerated){
            float dist = calculate_distance(x, z, (chunk_array[i].x) * CHUNK_SIZE + CHUNK_SIZE / 2.0f, (chunk_array[i].z) * CHUNK_SIZE + CHUNK_SIZE / 2.0f);
            if(dist > unload_distance){
                unload_chunk(&chunk_array[i]);
                chunk_info->chunks_loaded--;
            }
        }
    }
}

Chunk_info_t init_chunks(int num_chunks) {
    Chunk_info_t chunk_info;
    chunk_info.total_chunks = num_chunks;
    chunk_info.chunks_loaded = 0;
    chunk_info.chunk_array = calloc(num_chunks, sizeof(Chunk_t));
    
    // Pre-allocate memory for MAXIMUM resolution (LOD 0)
    for(int i = 0; i < num_chunks; i++){
        int max_resolution = 32;  // Highest detail
        int max_vertices = (max_resolution + 1) * (max_resolution + 1);
        int max_indices = max_resolution * max_resolution * 6;
        
        chunk_info.chunk_array[i].vertices = calloc(max_vertices * 6, sizeof(float));
        chunk_info.chunk_array[i].indices = calloc(max_indices, sizeof(unsigned int));
        chunk_info.chunk_array[i].grassInstances = calloc(10000, sizeof(Grass_t));
        
        chunk_info.chunk_array[i].isGenerated = false;
        chunk_info.chunk_array[i].isLoaded = false;
        chunk_info.chunk_array[i].lodLevel = -1;
    }
    
    return chunk_info;
}

void render_chunk_ground(Chunk_t *chunk){
    glBindVertexArray(chunk->VAO);
    glDrawElements(GL_TRIANGLES, chunk->indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    return;
}

void render_chunk_grass(Chunk_t *chunk, GLuint grassVAO_High, GLuint grassVAO_Low) {
    if(!chunk->isLoaded || chunk->grassCount == 0) return;
    
    if(chunk->grassLODLevel == 0) {
        // High detail grass - use 7-vertex mesh
        glBindVertexArray(grassVAO_High);
        glBindBuffer(GL_ARRAY_BUFFER, chunk->grassInstanceVBO);
        
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)0);
        glEnableVertexAttribArray(2);
        glVertexAttribDivisor(2, 1);
        
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribDivisor(3, 1);
        
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 7, chunk->grassCount);
    } else if (chunk->grassLODLevel == 1) {
        // Low detail grass - use 3-vertex mesh
        glBindVertexArray(grassVAO_Low);
        glBindBuffer(GL_ARRAY_BUFFER, chunk->grassInstanceVBO);
        
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)0);
        glEnableVertexAttribArray(2);
        glVertexAttribDivisor(2, 1);
        
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Grass_t), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribDivisor(3, 1);
        
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 3, chunk->grassCount);
    }
    
    glBindVertexArray(0);
}

// Render only terrain for all chunks
void render_terrain_only(Chunk_info_t *chunk_info, int num_chunks) {
    Chunk_t *chunk_array = chunk_info->chunk_array;
    
    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isLoaded){
            render_chunk_ground(&chunk_array[i]);
        }
    }
}

// Render only grass for all chunks
void render_grass_only(Chunk_info_t *chunk_info, int num_chunks, GLuint grassVAO_High, GLuint grassVAO_Low) {
    Chunk_t *chunk_array = chunk_info->chunk_array;
    
    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isLoaded){
            render_chunk_grass(&chunk_array[i], grassVAO_High, grassVAO_Low);  // Pass both VAOs
        }
    }
}

void render_chunks(Chunk_info_t *chunk_info, int num_chunks, Camera_t* camera, GLuint grassVAO_High, GLuint grassVAO_Low){
    Chunk_t *chunk_array = chunk_info->chunk_array;

    // Render all loaded chunks
    for(int i = 0; i < num_chunks; i++){
        if(chunk_array[i].isLoaded){
            render_chunk_ground(&chunk_array[i]);
            render_chunk_grass(&chunk_array[i], grassVAO_High, grassVAO_Low);  // Pass both VAOs
        }
    }
}

int calculate_lod_level(float distance) {
    if (distance < 100.0f) return 0;      // High detail (resolution 32)
    else if (distance < 200.0f) return 1; // Medium detail (resolution 16)
    else if (distance < 350.0f) return 2; // Low detail (resolution 8)
    else return 3;                        // Very low detail (resolution 4)
}

int calculate_lod_level_grass(float distance){
    if (distance < 15.0f) return 0;      // High detail (dense grass)
    else if (distance < 50) return 1;
    else return 2;                        // Low detail (not dense grass)
}

int get_resolution_for_lod(int lodLevel) {
    switch(lodLevel) {
        case 0: return 32;  // High detail
        case 1: return 16;  // Medium detail
        case 2: return 8;   // Low detail
        case 3: return 4;   // Very low detail
        default: return 16;
    }
}
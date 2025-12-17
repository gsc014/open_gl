#include <math.h>
#include <stdlib.h>

// Permutation table for Perlin noise
static int p[512];

// Initialize permutation table
void initPerlin() {
    int permutation[256];
    for (int i = 0; i < 256; i++) {
        permutation[i] = i;
    }
    
    // Shuffle
    for (int i = 255; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = permutation[i];
        permutation[i] = permutation[j];
        permutation[j] = temp;
    }
    
    // Duplicate for overflow
    for (int i = 0; i < 256; i++) {
        p[i] = permutation[i];
        p[256 + i] = permutation[i];
    }
}

// Fade function
static float fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

// Linear interpolation
static float lerp(float t, float a, float b) {
    return a + t * (b - a);
}

// Gradient function
static float grad(int hash, float x, float y) {
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : h == 12 || h == 14 ? x : 0;
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

// 2D Perlin noise function
float perlin2D(float x, float y) {
    // Find unit square
    int X = (int)floor(x) & 255;
    int Y = (int)floor(y) & 255;
    
    // Find relative x, y in square
    x -= floor(x);
    y -= floor(y);
    
    // Compute fade curves
    float u = fade(x);
    float v = fade(y);
    
    // Hash coordinates of square corners
    int A = p[X] + Y;
    int AA = p[A];
    int AB = p[A + 1];
    int B = p[X + 1] + Y;
    int BA = p[B];
    int BB = p[B + 1];
    
    // Blend results from corners
    return lerp(v,
        lerp(u, grad(p[AA], x, y), grad(p[BA], x - 1, y)),
        lerp(u, grad(p[AB], x, y - 1), grad(p[BB], x - 1, y - 1))
    );
}

// Octave Perlin noise (multiple frequencies for detail)
float octavePerlin2D(float x, float y, int octaves, float persistence) {
    float total = 0.0f;
    float frequency = 1.0f;
    float amplitude = 1.0f;
    float maxValue = 0.0f;
    
    for (int i = 0; i < octaves; i++) {
        total += perlin2D(x * frequency, y * frequency) * amplitude;
        
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= 2.0f;
    }
    
    return total / maxValue;
}
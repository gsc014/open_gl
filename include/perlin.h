#ifndef PERLIN_H
#define PERLIN_H

void initPerlin();
float perlin2D(float x, float y);
float octavePerlin2D(float x, float y, int octaves, float persistence);

#endif
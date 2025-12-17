#ifndef SHADER_H
#define SHADER_H

#include <GL/glew.h>

// Function to read shader source from file
char* readShaderFile(const char* filePath);

// Function to compile a shader
GLuint compileShader(GLenum type, const char* source);

// Function to create shader program
GLuint createShaderProgram(const char* vertexPath, const char* fragmentPath);

#endif

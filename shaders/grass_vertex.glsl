#version 330 core

layout (location = 0) in vec3 aPos;           // Base mesh position
layout (location = 1) in vec3 aColor;         // Base mesh color
layout (location = 2) in vec3 aInstancePos;   // Instance position
layout (location = 3) in float aRotation;     // Instance rotation

out vec3 FragColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float time;  // Pass from CPU

void main()
{
    // Rotate the vertex around Y axis
    float s = sin(aRotation);
    float c = cos(aRotation);
    mat3 rot = mat3(
        c, 0.0, s,
        0.0, 1.0, 0.0,
        -s, 0.0, c
    );
    
    // Apply rotation, then translate to instance position
    vec3 rotatedPos = rot * aPos;
    
    // Sway the top vertex
    float sway = 1.0;
    float swoy = 1.0;
    if (rotatedPos.y > 0.01) {
        sway = sin(time * 1.0 + aInstancePos.x + aInstancePos.z) * 0.01;
        swoy = cos(time * 0.8 + aInstancePos.x * 0.5) * 0.01;
        
        // Square the Y value to make top sway way more
        float bendFactor = rotatedPos.y * rotatedPos.y * 100.0;
        
        rotatedPos.x += sway * bendFactor;
        rotatedPos.z += swoy * bendFactor;
    }
    
    vec3 worldPos = rotatedPos + aInstancePos;
    
    gl_Position = projection * view * model * vec4(worldPos, 1.0);
    // FragColor = aColor + (mod(sway * swoy, 0.5));
    FragColor = aColor;
}
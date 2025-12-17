# OpenGL Cube Project

A simple OpenGL project that renders a rotating cube with camera controls.

## Dependencies

- **SDL2**: Window management and input handling
- **OpenGL**: Graphics rendering
- **GLEW**: OpenGL extension loading
- **cglm**: Mathematics library for 3D transformations (GLM for C)

## Building

### Windows

1. Install dependencies (using vcpkg is recommended):
```powershell
vcpkg install sdl2 glew cglm --triplet=x64-windows
```

2. Build with CMake:
```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path to vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build .
```

### Linux

1. Install dependencies:
```bash
sudo apt-get install libsdl2-dev libglew-dev libcglm-dev
```

2. Build with CMake:
```bash
mkdir build
cd build
cmake ..
make
```

## Controls

- **W/A/S/D**: Move camera forward/left/backward/right
- **Space**: Move camera up
- **Left Shift**: Move camera down
- **Mouse**: Look around
- **ESC**: Exit application

## Project Structure

```
open_gl/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── shader.h
│   └── camera.h
├── src/
│   ├── main.c
│   ├── shader.c
│   └── camera.c
└── shaders/
    ├── vertex.glsl
    └── fragment.glsl
```

## Features

- Renders a colored 3D cube
- First-person camera controls
- Mouse look
- Keyboard movement (WASD + Space/Shift)
- Rotating cube animation
- Modern OpenGL (Core Profile 3.3+)

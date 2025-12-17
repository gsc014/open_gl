# Building the OpenGL Cube Project on Windows

## Option 1: Using MSYS2 (Recommended - Easiest)

### 1. Install MSYS2
Download and install from: https://www.msys2.org/

### 2. Open MSYS2 MINGW64 terminal and install dependencies:
```bash
pacman -S mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-glew mingw-w64-x86_64-cglm
```

### 3. Build the project:
```bash
cd /c/Users/schiv/open_gl
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
cmake --build .
```

cd /c/Users/schiv/open_gl
cmake --build ./build/ && ./build/OpenGLCube.exe

### 4. Run:
```bash
./OpenGLCube.exe
```

---

## Option 2: Using Visual Studio (If you have it installed)

### 1. Install Visual Studio 2022 Community
- Download from: https://visualstudio.microsoft.com/downloads/
- During installation, select "Desktop development with C++"

### 2. Install vcpkg:
Open PowerShell as Administrator:
```powershell
cd C:\
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

### 3. Install dependencies:
```powershell
cd C:\vcpkg
.\vcpkg install sdl2 glew cglm --triplet=x64-windows
```

### 4. Open "x64 Native Tools Command Prompt for VS 2022" and build:
```cmd
cd C:\Users\schiv\open_gl
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

### 5. Run:
```cmd
Release\OpenGLCube.exe
```

---

## Option 3: Manual Library Setup (Advanced)

If you want to manually download libraries:

1. Download pre-built libraries:
   - SDL2: https://github.com/libsdl-org/SDL/releases
   - GLEW: http://glew.sourceforge.net/
   - cglm: https://github.com/recp/cglm/releases

2. Extract them and set CMake variables:
```powershell
cmake .. -DSDL2_DIR="path/to/SDL2" -DGLEW_DIR="path/to/GLEW" -Dcglm_DIR="path/to/cglm"
```

---

## Recommended: MSYS2 Method

The MSYS2 method is the fastest and easiest. After installing MSYS2:

1. Open "MSYS2 MINGW64" (not MSYS2 MSYS)
2. Run the pacman command above to install everything
3. Build and run the project

The executable will be in the `build` directory.

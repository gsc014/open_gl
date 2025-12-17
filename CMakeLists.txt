cmake_minimum_required(VERSION 3.15)
project(OpenGLCube C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

# SDL2
find_package(SDL2 QUIET)
if(NOT SDL2_FOUND)
    message(STATUS "SDL2 not found via find_package, trying pkg-config...")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
endif()

# GLM (cglm) is header-only, try to find it
find_package(cglm QUIET CONFIG)
if(NOT cglm_FOUND)
    message(STATUS "cglm not found via find_package, assuming headers are available in system paths")
endif()

# Source files
set(SOURCES
    src/main.c
    src/shader.c
    src/camera.c
    src/input.c
    src/perlin.c
    src/chunk.c    # Add this line!
)

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OPENGL_INCLUDE_DIR}
    ${GLEW_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(${PROJECT_NAME}
    ${OPENGL_LIBRARIES}
    GLEW::GLEW
    ${SDL2_LIBRARIES}
    cglm
)

# Copy shaders to build directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shaders
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

cmake_minimum_required(VERSION 3.20)

project(shd4)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp REQUIRED)


add_executable(${CMAKE_PROJECT_NAME} 
    external/glad/src/gl.c 
    src/main.cpp 
    src/glslprogram.cpp 
    src/camera.cpp 
    src/window.cpp 
    src/model.cpp 
    src/mesh.cpp 
    src/texture.cpp 
    src/skybox.cpp
    src/material.cpp
    src/framebuffer.cpp
    src/gbuffer.cpp
    src/mesh_helpers.cpp
    src/texture_helpers.cpp
    src/math.cpp
    src/particle_data.cpp
    src/particle_system.cpp
    src/noise_tex.cpp
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE external/glad/include external/stb)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE glfw OpenGL::GL glm::glm assimp::assimp)
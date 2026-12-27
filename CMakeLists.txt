cmake_minimum_required(VERSION 3.20)

project(shd4)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp REQUIRED)
find_package(Freetype REQUIRED)
find_package(meshoptimizer CONFIG REQUIRED)

file(GLOB_RECURSE SHD4_SOURCES CONFIGURE_DEPENDS src/*.cpp)

set(IMGUI_DIR external/imgui)
set(IMGUI_DIR external/imgui)
set(IMGUIZMO_DIR external/imguizmo)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUIZMO_DIR}/ImGuizmo.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR}
  ${IMGUI_DIR}/backends ${IMGUIZMO_DIR}
)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
target_compile_definitions(imgui PUBLIC GL_SILENCE_DEPRECATION)


add_executable(${PROJECT_NAME}
    external/glad/src/gl.c
    external/miniaudio/miniaudio.c
    ${SHD4_SOURCES}
)


target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    src/core src/gl src/mesh src/rendering src/ui
    src/particles src/scenes src/utils src/audio
    src/animation src/physics
    external/glad/include
    external/miniaudio
    external/stb
    external/imgui
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    glfw
    OpenGL::GL
    glm::glm
    assimp::assimp
    imgui
    Freetype::Freetype
    meshoptimizer::meshoptimizer
)

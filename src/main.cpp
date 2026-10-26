#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <cstring>
#include <iostream>

#include "glslprogram.hpp"

void initVao(GLuint vaoHandle) {

  // clang-format off
  float vertexData[] = {
    // x, y, z      u, v
        -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,
         0.8f, -0.8f, 0.0f, 1.0f, 0.0f,
         0.8f,  0.8f, 0.0f, 1.0f, 1.0f,
         -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,
          0.8f, 0.8f, 0.0f, 1.0f, 1.0f,
          -0.8f, 0.8f, 0.0f, 0.0f, 1.0f
     };

  // clang-format on

  // Creating buffers
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);

  // Populate the vertex buffer
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ARRAY_BUFFER, 30 * sizeof(float), vertexData, GL_STATIC_DRAW);

  // Create and setup vertex array object
  glGenVertexArrays(1, &vaoHandle);
  glBindVertexArray(vaoHandle);

  // Enable vertex attribute arrays
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);

  // Bind the vbo
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);

  // Map index 0 to the position part
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 5, nullptr);

  // Map index 1 to the texture part
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 5,
                        (void *)(sizeof(float) * 3));

  // Unbind the vao
  glBindVertexArray(0);
}

void checkGL(const char *where) {
  GLenum err;
  while ((err = glGetError()) != GL_NO_ERROR) {
    std::cerr << "GL error 0x" << std::hex << err << std::dec
              << " at: " << where << "\n";
  }
}

int main() {
  if (!glfwInit()) {
    std::cerr << "Unable to initialize GLFW!\n";
    return EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

  GLFWwindow *window = glfwCreateWindow(800, 600, "shd4", nullptr, nullptr);

  if (!window) {
    std::cerr << "Unable to create window!\n";
    glfwTerminate();
    return EXIT_FAILURE;
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
    std::cerr << "Unable to load OpenGL functions!\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_FAILURE;
  }
  checkGL("after gladLoadGL");

  GLuint vaoHandle;
  initVao(vaoHandle);
  glBindVertexArray(vaoHandle);
  checkGL("after vao initVao");

  GLSLProgram program;
  try {
    program.compileShader("shaders/basic.vert.glsl");
    program.compileShader("shaders/basic.frag.glsl");
    program.link();
    program.validate();
    program.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  while (!glfwWindowShouldClose(window)) {
    // draw first and then render
    glClear(GL_COLOR_BUFFER_BIT);

    glBindVertexArray(vaoHandle);
    checkGL("after bind vao");

    glDrawArrays(GL_TRIANGLES, 0, 6);
    checkGL("after draw");

    glfwSwapBuffers(window);
    glfwPollEvents();

    glBindVertexArray(0);
  }

  glfwDestroyWindow(window);
  glfwTerminate();
  return EXIT_SUCCESS;
}
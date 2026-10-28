#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <cstring>
#include <iostream>

#include "glslprogram.hpp"

void initCube(GLuint &vaoHandle, GLsizei &indexCount) {
  // clang-format off
  float vertexData[] = {
    // x, y, z          nx, ny, nz
    // front (+Z)
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
    // back (-Z)
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,
    // right (+X)
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
    // left (-X)
    -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f,
    -0.5f, -0.5f,  0.5f, -1.0f, 0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f, 0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f, 0.0f, 0.0f,
    // top (+Y)
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
    // bottom (-Y)
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f, 0.0f,
  };

  unsigned int indices[] = {
     0,  1,  2,   0,  2,  3,   // front
     4,  5,  6,   4,  6,  7,   // back
     8,  9, 10,   8, 10, 11,   // right
    12, 13, 14,  12, 14, 15,   // left
    16, 17, 18,  16, 18, 19,   // top
    20, 21, 22,  20, 22, 23,   // bottom
  };
  // clang-format on
  indexCount = 36;

  glGenVertexArrays(1, &vaoHandle);
  glBindVertexArray(vaoHandle);

  GLuint vbo;
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertexData), vertexData, GL_STATIC_DRAW);

  GLuint ebo;
  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); // recorded inside the VAO
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
               GL_STATIC_DRAW);

  glEnableVertexAttribArray(0); // VertexPosition
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 6, nullptr);

  glEnableVertexAttribArray(1); // VertexNormal
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 6,
                        (void *)(sizeof(float) * 3));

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

  int w, h;
  glfwGetFramebufferSize(window, &w, &h);

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
    std::cerr << "Unable to load OpenGL functions!\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_FAILURE;
  }
  checkGL("after gladLoadGL");

  GLuint vaoHandle;
  GLsizei indexCount;
  initCube(vaoHandle, indexCount);
  checkGL("after vao initVao");

  GLSLProgram program;
  try {
    program.compileShader("shaders/phong.vert.glsl");
    program.compileShader("shaders/phong.frag.glsl");
    program.link();
    program.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  glEnable(GL_DEPTH_TEST);

  glm::mat4 model{glm::mat4(1.0f)};
  model = glm::rotate(model, glm::radians(-35.0f), glm::vec3(1.0f, 0.0f, 0.0f));
  model = glm::rotate(model, glm::radians(35.0f), glm::vec3(0.0f, 1.0f, 0.0f));

  glm::mat4 view{glm::lookAt(glm::vec3(0.0f, 0.0f, 2.0f),
                             glm::vec3(0.0f, 0.0f, 0.0f),
                             glm::vec3(0.0f, 1.0f, 0.0f))};

  glm::mat4 projection{glm::perspective(
      glm::radians(70.0f), static_cast<float>(w) / h, 0.3f, 100.0f)};

  glm::mat4 mv = view * model;
  glm::mat3 normalMatrix{glm::transpose(glm::inverse(glm::mat3(mv)))};

  // LightInfo
  program.setUniform("Light.Position",
                     view * glm::vec4(5.0f, 5.0f, 2.0f, 1.0f));
  program.setUniform("Light.La", 0.4f, 0.4f, 0.4f);
  program.setUniform("Light.Ld", 1.0f, 1.0f, 1.0f);
  program.setUniform("Light.Ls", 1.0f, 1.0f, 1.0f);

  // MaterialInfo
  program.setUniform("Material.Ka", 0.9f, 0.5f, 0.3f);
  program.setUniform("Material.Kd", 0.9f, 0.5f, 0.3f);
  program.setUniform("Material.Ks", 0.8f, 0.8f, 0.8f);
  program.setUniform("Material.Shininess", 100.0f);

  // Matrices
  program.setUniform("ModelViewMatrix", mv);
  program.setUniform("NormalMatrix", normalMatrix);
  program.setUniform("ProjectionMatrix", projection);
  program.setUniform("MVP", projection * mv);

  while (!glfwWindowShouldClose(window)) {
    // draw first and then render
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBindVertexArray(vaoHandle);
    checkGL("after bind vao");

    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    checkGL("after draw");

    glfwSwapBuffers(window);
    glfwPollEvents();

    glBindVertexArray(0);
  }

  glfwDestroyWindow(window);
  glfwTerminate();
  return EXIT_SUCCESS;
}
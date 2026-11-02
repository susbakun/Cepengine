#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <cstring>
#include <iostream>

#include "camera.hpp"
#include "check.hpp"
#include "glslprogram.hpp"
#include "model.hpp"
#include "window.hpp"

void setMatrices(GLSLProgram &program, const glm::mat4 &projectionMatrix,
                 const glm::mat4 &viewMatrix, const glm::mat4 &modelMatrix) {

  glm::mat4 mv{viewMatrix * modelMatrix};
  glm::mat3 normalMatrix{glm::transpose(glm::inverse(glm::mat3(mv)))};

  // Matrices
  program.setUniform("ModelMatrix", modelMatrix);
  program.setUniform("ViewMatrix", viewMatrix);
  program.setUniform("NormalMatrix", normalMatrix);
  program.setUniform("ProjectionMatrix", projectionMatrix);
}

int main() {
  Window mainWindow{};
  mainWindow.initilize();

  Model teapot;
  teapot.loadModel("Models/teapot.obj");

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

  Camera cam{glm::vec3{0.0f, 0.0f, 0.0f},
             glm::vec3{0.0f, 1.0f, 0.0f},
             -90.0f,
             0.0f,
             45.0f,
             3.5f,
             1.0f};

  glm::mat4 model{glm::mat4(1.0f)};
  model = glm::translate(model, glm::vec3(0.0f, -0.45f, 0.0f));

  // LightsInfo
  float x, z;
  for (int i = 0; i < 4; i++) {
    x = 2.0f * cosf((glm::two_pi<float>() / 5) * i);
    z = 2.0f * sinf((glm::two_pi<float>() / 5) * i);
    program.setUniform(std::format("lights[{}].Position", i),
                       glm::vec4(x, 1.2f, z + 1.0f, 1.0f));
  }
  program.setUniform("lights[4].Position", glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));

  program.setUniform("lights[0].La", glm::vec3(0.0f, 0.2f, 0.2f));
  program.setUniform("lights[1].La", glm::vec3(0.0f, 0.0f, 0.2f));
  program.setUniform("lights[2].La", glm::vec3(0.2f, 0.0f, 0.0f));
  program.setUniform("lights[3].La", glm::vec3(0.0f, 0.2f, 0.0f));
  program.setUniform("lights[4].La", glm::vec3(0.2f, 0.2f, 0.2f));

  program.setUniform("lights[0].Ld", glm::vec3(0.0f, 0.8f, 0.8f));
  program.setUniform("lights[1].Ld", glm::vec3(0.0f, 0.0f, 0.8f));
  program.setUniform("lights[2].Ld", glm::vec3(0.8f, 0.0f, 0.0f));
  program.setUniform("lights[3].Ld", glm::vec3(0.0f, 0.8f, 0.0f));
  program.setUniform("lights[4].Ld", glm::vec3(0.8f, 0.8f, 0.8f));

  program.setUniform("lights[0].Ls", glm::vec3(1.0f, 1.0f, 1.0f));
  program.setUniform("lights[1].Ls", glm::vec3(1.0f, 1.0f, 1.0f));
  program.setUniform("lights[2].Ls", glm::vec3(1.0f, 1.0f, 1.0f));
  program.setUniform("lights[3].Ls", glm::vec3(1.0f, 1.0f, 1.0f));
  program.setUniform("lights[4].Ls", glm::vec3(1.0f, 1.0f, 1.0f));

  // MaterialInfo
  program.setUniform("Material.Ks", 0.1f, 0.1f, 0.1f);
  program.setUniform("Material.Kd", 0.9f, 0.5f, 0.3f);
  program.setUniform("Material.Ka", 0.9f, 0.5f, 0.3f);
  program.setUniform("Material.Shininess", 180.0f);

  double deltaTime{0.0};
  double lastTime{0.0};

  while (!mainWindow.getShouldClose()) {
    const auto now{glfwGetTime()};
    deltaTime = now - lastTime;
    lastTime = now;

    // draw first and then render
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glfwPollEvents();

    cam.keyControl(mainWindow.getKeys(), static_cast<float>(deltaTime));
    cam.mouseControl(mainWindow.getXChange(), mainWindow.getYChange());
    cam.scrollControl(mainWindow.getYScroll());

    glm::mat4 projectionMatrix{
        glm::perspective(glm::radians(cam.getCameraFOV()),
                         static_cast<float>(mainWindow.getBufferWidth()) /
                             mainWindow.getBufferHeight(),
                         0.1f, 100.0f)};

    // phong
    setMatrices(program, projectionMatrix, cam.calculateViewMatrix(), model);
    teapot.renderModel();
    checkGL("after draw");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
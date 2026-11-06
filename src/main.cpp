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
#include "material.hpp"
#include "model.hpp"
#include "texture.hpp"
#include "window.hpp"

void getGroundMesh(Mesh &mesh, float halfSize = 10.0f, float uvRepeat = 1.0f) {
  const float s = halfSize;

  // position (x, y, z)   normal (x, y, z)   uv (u, v)
  std::vector<GLfloat> vertices = {
      -s, 0.0f, -s, 0.0f, 1.0f, 0.0f, 0.0f,     0.0f,
      -s, 0.0f, s,  0.0f, 1.0f, 0.0f, 0.0f,     uvRepeat,
      s,  0.0f, s,  0.0f, 1.0f, 0.0f, uvRepeat, uvRepeat,
      s,  0.0f, -s, 0.0f, 1.0f, 0.0f, uvRepeat, 0.0f,
  };

  // Counter-clockwise when viewed from above, so the front face points up.
  std::vector<GLuint> indices = {
      0, 1, 2, 0, 2, 3,
  };

  mesh.createMesh(vertices, indices);
}

int main() {
  Window mainWindow{};
  mainWindow.initilize();

  Mesh ground;
  getGroundMesh(ground, 10.0f);

  Model teapot;
  teapot.loadModel("assets/models/teapot.obj");

  GLSLProgram program;
  try {
    program.compileShader("shaders/perfrag.vert.glsl");
    program.compileShader("shaders/perfrag.frag.glsl");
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
  program.setUniform("Light.La", glm::vec3(0.1f));
  program.setUniform("Light.Ld", glm::vec3(0.9f));
  program.setUniform("Light.Ls", glm::vec3(1.0f));

  // FogInfo
  program.setUniform("Fog.MaxDist", 30.0f);
  program.setUniform("Fog.MinDist", 1.0f);
  program.setUniform("Fog.Color", glm::vec3(0.5f, 0.5f, 0.5f));

  // SpotLightInfo
  program.setUniform("Spot.La", glm::vec3(0.5f));
  program.setUniform("Spot.Ld", glm::vec3(0.9f));
  program.setUniform("Spot.Ls", glm::vec3(1.0f));
  program.setUniform("Spot.Exponent", 50.0f);
  program.setUniform("Spot.Cutoff", glm::radians(15.0f));

  Material teapotMaterial{glm::vec3{0.9f, 0.5f, 0.3f},
                          glm::vec3{0.9f, 0.5f, 0.3f},
                          glm::vec3{0.1, 0.1, 0.1f}, 100.0f};

  Material groundMaterial{glm::vec3{0.4f, 0.4f, 0.4f},
                          glm::vec3{0.4f, 0.4f, 0.4f},
                          glm::vec3{0.1, 0.1, 0.1f}, 100.0f};

  double deltaTime{0.0};
  double lastTime{0.0};

  Texture brick{"assets/textures/brick1.jpg"};
  brick.loadTexture();

  // Used when we don't want to use a texture image
  Texture white{"assets/textures/white.png"};
  white.loadTexture();

  program.setUniform("Tex1", 0);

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

    program.setScene(projectionMatrix, cam.calculateViewMatrix(), model,
                     teapotMaterial);
    white.useTexture();
    teapot.renderModel();
    checkGL("after draw");

    brick.useTexture();
    program.setScene(projectionMatrix, cam.calculateViewMatrix(), model,
                     groundMaterial);
    ground.renderMesh();
    checkGL("after draw");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
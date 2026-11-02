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

void setMatrices(GLSLProgram &program, const glm::mat4 &projectionMatrix,
                 const glm::mat4 &viewMatrix, const glm::mat4 &modelMatrix,
                 const Material mat) {

  glm::mat4 mv{viewMatrix * modelMatrix};
  glm::mat3 normalMatrix{glm::transpose(glm::inverse(glm::mat3(mv)))};

  // Light
  float angle{0.957283f};
  glm::vec4 lightWorldPos{10.0f * cos(angle), 3.0f, 10.0f * sin(angle), 1.0f};
  program.setUniform("Light.Position", viewMatrix * lightWorldPos);

  // SpotLight
  glm::vec4 spotWorldPos{10.0f * cos(angle), 10.0f, 10.0f * sin(angle), 1.0};
  program.setUniform("Spot.Position", glm::vec4(viewMatrix * spotWorldPos));
  glm::vec3 spotDirWorld{glm::normalize(glm::vec4(0.0f) - spotWorldPos)};
  program.setUniform("Spot.Direction", glm::mat3(viewMatrix) * spotDirWorld);

  // Material
  program.setUniform("Material.Ka", mat.m_ka);
  program.setUniform("Material.Kd", mat.m_kd);
  program.setUniform("Material.Ks", mat.m_ks);
  program.setUniform("Material.Shininess", mat.m_shininess);

  // Matrices
  program.setUniform("ModelMatrix", modelMatrix);
  program.setUniform("ViewMatrix", viewMatrix);
  program.setUniform("NormalMatrix", normalMatrix);
  program.setUniform("ProjectionMatrix", projectionMatrix);
}

int main() {
  Window mainWindow{};
  mainWindow.initilize();

  Mesh ground;
  getGroundMesh(ground, 10.0f);

  Model teapot;
  teapot.loadModel("Models/teapot.obj");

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
    setMatrices(program, projectionMatrix, cam.calculateViewMatrix(), model,
                teapotMaterial);
    teapot.renderModel();
    checkGL("after draw");

    setMatrices(program, projectionMatrix, cam.calculateViewMatrix(), model,
                groundMaterial);
    ground.renderMesh();
    checkGL("after draw");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
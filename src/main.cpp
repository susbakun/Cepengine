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
#include "skybox.hpp"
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

  Model ogre;
  ogre.loadModel("assets/models/ogre.obj");

  GLSLProgram program;
  try {
    program.compileShader("shaders/cubemap_reflect.vert.glsl");
    program.compileShader("shaders/cubemap_reflect.frag.glsl");
    program.link();
    program.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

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

  program.setUniform("ReflectFactor", 0.85f);
  program.setUniform("MaterialColor", glm::vec4(0.5f, 0.5f, 0.5f, 1.0f));

  program.setUniform("CubeMapTex", 0);
  // program.setUniform("NormalMap", 1);
  // program.setUniform("HeightMap", 2);

  GLSLProgram skyboxProgram;
  try {
    skyboxProgram.compileShader("shaders/skybox.vert.glsl");
    skyboxProgram.compileShader("shaders/skybox.frag.glsl");
    skyboxProgram.link();
    skyboxProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  skyboxProgram.setUniform("SkyBoxTex", 0);

  Skybox skybox{"assets/textures/skybox/mountain", ".jpg"};

  Camera cam{glm::vec3{0.0f, 0.0f, 0.0f},
             glm::vec3{0.0f, 1.0f, 0.0f},
             -90.0f,
             0.0f,
             45.0f,
             3.5f,
             1.0f};

  Material copperMaterial{glm::vec3{0.9f, 0.5f, 0.3f},
                          glm::vec3{0.9f, 0.5f, 0.3f},
                          glm::vec3{1.0f, 1.0f, 1.0f}, 128.0f};

  Material matteMaterial{glm::vec3{0.3f, 0.3f, 0.3f},
                         glm::vec3{0.4f, 0.4f, 0.4f},
                         glm::vec3{0.05f, 0.05f, 0.05f}, 4.0f};

  double deltaTime{0.0};
  double lastTime{0.0};

  // Diffuse textures
  Texture ogre_t{"assets/textures/diffuse/ogre_diffuse.png"};
  ogre_t.loadTexture();

  // Normal maps
  Texture ogre_n{"assets/textures/normal/ogre_normalmap.png"};
  ogre_n.loadTexture();

  // Height Maps
  Texture ogre_h{"assets/textures/height/ogre_heightmap.png"};
  ogre_h.loadTexture();

  glm::mat4 modelMatrix{glm::mat4(1.0f)};
  modelMatrix = glm::translate(modelMatrix, glm::vec3{0.0f, 0.0f, -2.0f});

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

    glm::mat4 viewMatrix{cam.calculateViewMatrix()};

    // Rendering skybox
    glDepthMask(GL_FALSE); // skybox shouldn't write to depth buffer
    skyboxProgram.use();
    glm::mat4 skyView = glm::mat4(glm::mat3(viewMatrix));
    skyboxProgram.setUniform("MVP", projectionMatrix * skyView);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.m_textureId);
    skybox.m_mesh.renderMesh();
    checkGL("after draw");
    glDepthMask(GL_TRUE);

    // main scene
    program.use();
    program.setFrameUniforms(projectionMatrix, viewMatrix);
    program.setObjectUniforms(modelMatrix, viewMatrix, matteMaterial);
    // ogre_t.useTexture();
    // ogre_n.useTexture(GL_TEXTURE1);
    // ogre_h.useTexture(GL_TEXTURE2);
    program.setUniform("WorldCameraPosition", cam.getCameraPosition());
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.m_textureId);
    ogre.renderModel();
    checkGL("after draw");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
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
#include "framebuffer.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "model.hpp"
#include "skybox.hpp"
#include "texture.hpp"
#include "window.hpp"

Mesh getQuad(float halfSize = 1.0f, float uvRepeat = 1.0f) {
  const float s = halfSize;

  // clang-format off
  // position (3)    normal (3)      uv (2)               tangent (4)
  std::vector<GLfloat> vertices = {
      -s, -s, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,     0.0f,     1.0f, 0.0f, 0.0f, 1.0f,  // bottom-left
       s, -s, 0.0f,  0.0f, 0.0f, 1.0f,  uvRepeat, 0.0f,     1.0f, 0.0f, 0.0f, 1.0f,  // bottom-right
       s,  s, 0.0f,  0.0f, 0.0f, 1.0f,  uvRepeat, uvRepeat, 1.0f, 0.0f, 0.0f, 1.0f,  // top-right
      -s,  s, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,     uvRepeat, 1.0f, 0.0f, 0.0f, 1.0f,  // top-left
  };
  // clang-format on

  std::vector<GLuint> indices = {
      0, 1, 2, // counter-clockwise on screen
      0, 2, 3,
  };

  return Mesh{vertices, indices};
}

int main() {
  Window mainWindow{};
  mainWindow.initilize();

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

  Skybox skybox{"assets/textures/skybox/mountain", ".jpg"};

  // Post process shaders
  GLSLProgram edgeProgram;
  try {
    edgeProgram.compileShader("shaders/edge.vert.glsl");
    edgeProgram.compileShader("shaders/edge.frag.glsl");
    edgeProgram.link();
    edgeProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  edgeProgram.setUniform("EdgeThreshold", 0.05f);
  edgeProgram.setUniform("RenderTex", 5);

  Camera cam{glm::vec3{0.0f, 0.0f, 0.0f},
             glm::vec3{0.0f, 1.0f, 0.0f},
             -90.0f,
             0.0f,
             45.0f,
             3.5f,
             1.0f};

  // Ogre
  Model ogre{"assets/models/ogre.obj"};
  Material ogre_m{};
  Texture ogre_t{"assets/textures/diffuse/ogre_diffuse.png"};
  Texture ogre_n{"assets/textures/normal/ogre_normalmap.png"};
  Texture ogre_h{"assets/textures/height/ogre_heightmap.png"};
  ogre_m.set("Material.Ka", glm::vec3{0.5f});
  ogre_m.set("Material.Kd", glm::vec3{0.5f});
  ogre_m.set("Material.Ks", glm::vec3{1.0f});
  ogre_m.set("Material.Shininess", 128.0f);
  ogre_m.set("BaseTex", &ogre_t);
  ogre_m.set("NormalMap", &ogre_n);
  ogre_m.set("HeightMap", &ogre_h);

  // Teapot
  Model teapot{"assets/models/teapot.obj"};
  Material teapot_m{};
  Texture white{"assets/textures/other/white.png"};
  teapot_m.set("Material.Ka", glm::vec3{0.9f, 0.5f, 0.3f});
  teapot_m.set("Material.Kd", glm::vec3{0.9f, 0.5f, 0.3f});
  teapot_m.set("Material.Ks", glm::vec3{1.0f, 1.0f, 1.0f});
  teapot_m.set("Material.Shininess", 128.0f);
  teapot_m.set("BaseTex", &white);
  teapot_m.set("NormalMap", &white);
  teapot_m.set("HeightMap", &white);

  // Ground
  Mesh rect{getQuad(1.0f)};
  Material quad_m{};
  quad_m.set("Material.Ka", glm::vec3{0.5f});
  quad_m.set("Material.Kd", glm::vec3{0.5f});
  quad_m.set("Material.Ks", glm::vec3{1.0f});
  quad_m.set("Material.Shininess", 50.0f);
  quad_m.set("BaseTex", &white);
  quad_m.set("NormalMap", &white);
  quad_m.set("HeightMap", &white);

  // Textures
  Texture flower{"assets/textures/diffuse/flower.png", GL_CLAMP_TO_BORDER};

  double deltaTime{0.0};
  double lastTime{0.0};

  glm::mat4 modelMatrix{glm::mat4(1.0f)};

  // Framebuffers
  int width;
  int height;
  glfwGetFramebufferSize(&mainWindow.getWindow(), &width, &height);
  Framebuffer fboHandle{width, height};

  while (!mainWindow.getShouldClose()) {
    const auto now{glfwGetTime()};
    deltaTime = now - lastTime;
    lastTime = now;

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
    // glDepthMask(GL_FALSE); // skybox shouldn't write to depth buffer
    // skyboxProgram.use();
    // glm::mat4 skyView = glm::mat4(glm::mat3(viewMatrix));
    // skyboxProgram.setUniform("MVP", projectionMatrix * skyView);
    // skybox.bind_cubemap(skyboxProgram);
    // skybox.m_mesh->renderMesh();
    // checkGL("after skybox draw");
    // glDepthMask(GL_TRUE);

    // Render to Tex
    fboHandle.use();
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    program.use();

    modelMatrix = glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -2.0f});
    program.setFrameUniforms(projectionMatrix, viewMatrix);
    program.setObjectUniforms(modelMatrix, viewMatrix);
    teapot_m.bind(program);
    teapot.renderModel();
    checkGL("after teapot draw");

    // Main scene
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_CULL_FACE);
    edgeProgram.use();
    fboHandle.bindTexture(5);
    rect.renderMesh();
    checkGL("after rect draw");
    glEnable(GL_CULL_FACE);

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
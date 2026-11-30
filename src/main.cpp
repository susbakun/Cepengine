#include <cmath>
#include <format>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>

#include "camera.hpp"
#include "check.hpp"
#include "framebuffer.hpp"
#include "gbuffer.hpp"
#include "glslprogram.hpp"
#include "helpers.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "model.hpp"
#include "random.hpp"
#include "skybox.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"
#include "window.hpp"

int main() {
  Window mainWindow{};
  mainWindow.initilize();

  int width;
  int height;
  glfwGetFramebufferSize(&mainWindow.getWindow(), &width, &height);

  Random rand{};

  GLSLProgram lightingProgram;
  try {
    lightingProgram.compileShader("shaders/postp.vert.glsl");
    lightingProgram.compileShader("shaders/lighting.frag.glsl");
    lightingProgram.link();
    lightingProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  // LightsInfo
  lightingProgram.setUniform("Light.La", glm::vec3(0.1f));
  lightingProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  lightingProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  // SpotLightInfo
  lightingProgram.setUniform("Spot.La", glm::vec3(0.5f));
  lightingProgram.setUniform("Spot.Ld", glm::vec3(3.0, 1.2, 0.2));
  lightingProgram.setUniform("Spot.Ls", glm::vec3(5.0, 2.0, 0.5));
  lightingProgram.setUniform("Spot.Exponent", 50.0f);
  lightingProgram.setUniform("Spot.Cutoff", glm::radians(15.0f));

  // Samplers
  lightingProgram.setUniform("PositionTex", 0);
  lightingProgram.setUniform("NormalTex", 1);
  lightingProgram.setUniform("ColorTex", 2);
  lightingProgram.setUniform("AoTex", 3);

  // Skybox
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
  GLSLProgram brightPassProgram;
  try {
    brightPassProgram.compileShader("shaders/postp.vert.glsl");
    brightPassProgram.compileShader("shaders/brightpass.frag.glsl");
    brightPassProgram.link();
    brightPassProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  brightPassProgram.setUniform("RenderTex", 0);
  brightPassProgram.setUniform("LumThresh", 1.7f);

  GLSLProgram blurProgram;
  try {
    blurProgram.compileShader("shaders/postp.vert.glsl");
    blurProgram.compileShader("shaders/blur.frag.glsl");
    blurProgram.link();
    blurProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  std::array<float, 10> weights{};
  float sum{0.0f};
  float sigma2{25.0f};
  weights[0] = gauss(0, sigma2);
  for (int i{1}; i < 10; i++) {
    weights[i] = gauss(i, sigma2);
    sum += 2 * weights[i];
  }

  // Normalize the weights and set the uniform
  for (int i{}; i < 10; i++) {
    const auto uniformName{std::format("Weight[{}]", i)};
    blurProgram.setUniform(uniformName, weights[i] / sum);
  }
  blurProgram.setUniform("RenderTex", 0);

  GLSLProgram logLumProgram;
  try {
    logLumProgram.compileShader("shaders/postp.vert.glsl");
    logLumProgram.compileShader("shaders/loglum.frag.glsl");
    logLumProgram.link();
    logLumProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  logLumProgram.setUniform("RenderTex", 0);

  GLSLProgram hdrProgram;
  try {
    hdrProgram.compileShader("shaders/postp.vert.glsl");
    hdrProgram.compileShader("shaders/tonemap.frag.glsl");
    hdrProgram.link();
    hdrProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  const int maxLevel{
      static_cast<int>(std::floor(std::log2(std::max(width, height))))};

  hdrProgram.setUniform("MaxLevel", maxLevel);
  hdrProgram.setUniform("RenderTex", 0);
  hdrProgram.setUniform("LogLumTex", 1);
  hdrProgram.setUniform("BlurTex", 2);

  GLSLProgram gbufferProgram;
  try {
    gbufferProgram.compileShader("shaders/gbuffer.vert.glsl");
    gbufferProgram.compileShader("shaders/gbuffer.frag.glsl");
    gbufferProgram.link();
    gbufferProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  gbufferProgram.setUniform("BaseTex", 0);
  gbufferProgram.setUniform("NormalMap", 1);
  gbufferProgram.setUniform("HeightMap", 2);

  GLSLProgram ssaoProgram;
  try {
    ssaoProgram.compileShader("shaders/postp.vert.glsl");
    ssaoProgram.compileShader("shaders/ssao.frag.glsl");
    ssaoProgram.link();
    ssaoProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  int kernelSize{64};
  std::vector<float> kern(3 * kernelSize);
  for (std::size_t i{}; i < kernelSize; i++) {
    glm::vec3 randDir{rand.uniformHemisphere()};
    float scale{static_cast<float>(i * i) / (kernelSize * kernelSize)};
    randDir *= glm::mix(0.1f, 1.0f, scale);

    kern[i * 3 + 0] = randDir.x;
    kern[i * 3 + 1] = randDir.y;
    kern[i * 3 + 2] = randDir.z;
  }

  int size{4};
  std::vector<GLfloat> randDirections(3 * size * size);
  for (std::size_t i{}; i < size * size; i++) {
    glm::vec3 v{rand.uniformCircle()};
    randDirections[i * 3 + 0] = v.x;
    randDirections[i * 3 + 1] = v.y;
    randDirections[i * 3 + 2] = v.z;
  }

  Texture randTexture{size, size, randDirections.data(), TexturePresets::Noise};

  ssaoProgram.setUniform("PositionTex", 0);
  ssaoProgram.setUniform("NormalTex", 1);
  ssaoProgram.setUniform("NoiseTex", 2);
  for (int i{}; i < kernelSize; i++) {
    ssaoProgram.setUniform(
        std::format("SampleKernel[{}]", i),
        glm::vec3{kern[i * 3], kern[i * 3 + 1], kern[i * 3 + 2]});
  }
  ssaoProgram.setUniform("NoiseScale",
                         glm::vec2(width, height) / static_cast<float>(size));

  GLSLProgram ssaoBlurProgram;
  try {
    ssaoBlurProgram.compileShader("shaders/postp.vert.glsl");
    ssaoBlurProgram.compileShader("shaders/ssao_blur.frag.glsl");
    ssaoBlurProgram.link();
    ssaoBlurProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  ssaoBlurProgram.setUniform("AoTex", 0);

  GLSLProgram transparentProgram;
  try {
    transparentProgram.compileShader("shaders/gbuffer.vert.glsl");
    transparentProgram.compileShader("shaders/transparent.frag.glsl");
    transparentProgram.link();
    transparentProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  // LightsInfo
  transparentProgram.setUniform("Light.La", glm::vec3(0.1f));
  transparentProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  transparentProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  // SpotLightInfo
  transparentProgram.setUniform("Spot.La", glm::vec3(0.5f));
  transparentProgram.setUniform("Spot.Ld", glm::vec3(3.0, 1.2, 0.2));
  transparentProgram.setUniform("Spot.Ls", glm::vec3(5.0, 2.0, 0.5));
  transparentProgram.setUniform("Spot.Exponent", 50.0f);
  transparentProgram.setUniform("Spot.Cutoff", glm::radians(15.0f));

  ssaoBlurProgram.setUniform("BaseTex", 0);
  ssaoBlurProgram.setUniform("NormalMap", 1);

  GLSLProgram compositeProgram;
  try {
    compositeProgram.compileShader("shaders/postp.vert.glsl");
    compositeProgram.compileShader("shaders/oit_composite.frag.glsl");
    compositeProgram.link();
    compositeProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  compositeProgram.setUniform("AccumTex", 0);
  compositeProgram.setUniform("RevealTex", 1);

  GLSLProgram pointSpriteProgram;
  try {
    pointSpriteProgram.compileShader("shaders/pointsprite.vert.glsl");
    pointSpriteProgram.compileShader("shaders/pointsprite.geom.glsl");
    pointSpriteProgram.compileShader("shaders/pointsprite.frag.glsl");
    pointSpriteProgram.link();
    pointSpriteProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  pointSpriteProgram.setUniform("BaseTex", 0);
  pointSpriteProgram.setUniform("Size2", 0.15f);

  GLSLProgram wireframeProgram;
  try {
    wireframeProgram.compileShader("shaders/wireframe.vert.glsl");
    wireframeProgram.compileShader("shaders/wireframe.geom.glsl");
    wireframeProgram.compileShader("shaders/wireframe.frag.glsl");
    wireframeProgram.link();
    wireframeProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  float w2 = width / 2.0f;
  float h2 = height / 2.0f;
  glm::mat4 viewport = glm::mat4(
      glm::vec4(w2, 0.0f, 0.0f, 0.0f), glm::vec4(0.0f, h2, 0.0f, 0.0f),
      glm::vec4(0.0f, 0.0f, 1.0f, 0.0f), glm::vec4(w2 + 0, h2 + 0, 0.0f, 1.0f));

  wireframeProgram.setUniform("ViewportMatrix", viewport);

  // Line
  wireframeProgram.setUniform("Line.Width", 0.75f);
  wireframeProgram.setUniform("Line.Color",
                              glm::vec4(0.05f, 0.0f, 0.05f, 1.0f));

  // LightsInfo
  wireframeProgram.setUniform("Light.La", glm::vec3(0.1f));
  wireframeProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  wireframeProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  GLSLProgram silhouetteProgram;
  try {
    silhouetteProgram.compileShader("shaders/silhouette.vert.glsl");
    silhouetteProgram.compileShader("shaders/silhouette.geom.glsl");
    silhouetteProgram.compileShader("shaders/silhouette.frag.glsl");
    silhouetteProgram.link();
    silhouetteProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  // LightsInfo
  silhouetteProgram.setUniform("Light.La", glm::vec3(0.1f));
  silhouetteProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  silhouetteProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  silhouetteProgram.setUniform("EdgeWidth", 0.015f);
  silhouetteProgram.setUniform("PctExtend", 0.25f);
  silhouetteProgram.setUniform("LineColor",
                               glm::vec4(0.05f, 0.0f, 0.05f, 1.0f));

  GLSLProgram bezcurveProgram;
  try {
    bezcurveProgram.compileShader("shaders/flat.vert.glsl");
    bezcurveProgram.compileShader("shaders/bezcurve.tcs.glsl");
    bezcurveProgram.compileShader("shaders/bezcurve.tes.glsl");
    bezcurveProgram.compileShader("shaders/bezcurve.frag.glsl");
    bezcurveProgram.link();
    bezcurveProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  bezcurveProgram.setUniform("NumSegments", 50);
  bezcurveProgram.setUniform("NumStrips", 1);
  bezcurveProgram.setUniform("LineColor", glm::vec4(1.0f, 1.0f, 0.5f, 1.0f));

  GLSLProgram quadtessProgram;
  try {
    quadtessProgram.compileShader("shaders/flat.vert.glsl");
    quadtessProgram.compileShader("shaders/quadtess.tcs.glsl");
    quadtessProgram.compileShader("shaders/quadtess.tes.glsl");
    quadtessProgram.compileShader("shaders/quadtess.geom.glsl");
    quadtessProgram.compileShader("shaders/quadtess.frag.glsl");
    quadtessProgram.link();
    quadtessProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  quadtessProgram.setUniform("Inner", 4);
  quadtessProgram.setUniform("Outer", 4);
  quadtessProgram.setUniform("LineWidth", 1.5f);
  quadtessProgram.setUniform("LineColor", glm::vec4(0.05f, 0.0f, 0.05f, 1.0f));
  quadtessProgram.setUniform("QuadColor", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
  quadtessProgram.setUniform("ViewportMatrix", viewport);

  GLSLProgram surfacetessProgram;
  try {
    surfacetessProgram.compileShader("shaders/surface.vert.glsl");
    surfacetessProgram.compileShader("shaders/surfacetess.tcs.glsl");
    surfacetessProgram.compileShader("shaders/surfacetess.tes.glsl");
    surfacetessProgram.compileShader("shaders/surfacetess.geom.glsl");
    surfacetessProgram.compileShader("shaders/surfacetess.frag.glsl");
    surfacetessProgram.link();
    surfacetessProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  surfacetessProgram.setUniform("ViewportMatrix", viewport);
  surfacetessProgram.setUniform("TessLevel", 4);

  // Line
  surfacetessProgram.setUniform("Line.Width", 0.75f);
  surfacetessProgram.setUniform("Line.Color",
                                glm::vec4(0.05f, 0.0f, 0.05f, 1.0f));

  // LightsInfo
  surfacetessProgram.setUniform("Light.La", glm::vec3(0.1f));
  surfacetessProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  surfacetessProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  GLSLProgram surfaceDepthTessProgram;
  try {
    surfaceDepthTessProgram.compileShader("shaders/surface.vert.glsl");
    surfaceDepthTessProgram.compileShader("shaders/surfacedepthtess.tcs.glsl");
    surfaceDepthTessProgram.compileShader("shaders/surfacetess.tes.glsl");
    surfaceDepthTessProgram.compileShader("shaders/surfacetess.geom.glsl");
    surfaceDepthTessProgram.compileShader("shaders/surfacetess.frag.glsl");
    surfaceDepthTessProgram.link();
    surfaceDepthTessProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  surfaceDepthTessProgram.setUniform("ViewportMatrix", viewport);
  surfaceDepthTessProgram.setUniform("MinTessLevel", 2);
  surfaceDepthTessProgram.setUniform("MaxTessLevel", 15);
  surfaceDepthTessProgram.setUniform("MaxDepth", 20.0f);
  surfaceDepthTessProgram.setUniform("MinDepth", 2.0f);

  // Line
  surfaceDepthTessProgram.setUniform("Line.Width", 0.75f);
  surfaceDepthTessProgram.setUniform("Line.Color",
                                     glm::vec4(0.05f, 0.0f, 0.05f, 1.0f));

  // LightsInfo
  surfaceDepthTessProgram.setUniform("Light.La", glm::vec3(0.1f));
  surfaceDepthTessProgram.setUniform("Light.Ld", glm::vec3(0.8f));
  surfaceDepthTessProgram.setUniform("Light.Ls", glm::vec3(1.5f));

  Camera cam{glm::vec3{0.0f, 0.0f, 0.0f},
             glm::vec3{0.0f, 1.0f, 0.0f},
             -90.0f,
             0.0f,
             45.0f,
             3.5f,
             1.0f};

  // Textures
  Texture white{"assets/textures/other/white.png", TexturePresets::Diffuse};
  Texture gnormal{"assets/textures/normal/general_normal.png",
                  TexturePresets::Data};
  Texture flower{"assets/textures/diffuse/flower.png", TexturePresets::Diffuse};

  // Ogre
  Model ogre{"assets/models/ogre.obj"};
  Material ogre_m{};
  Texture ogre_t{"assets/textures/diffuse/ogre_diffuse.png",
                 TexturePresets::Diffuse};
  Texture ogre_n{"assets/textures/normal/ogre_normalmap.png",
                 TexturePresets::Data};
  Texture ogre_h{"assets/textures/height/ogre_heightmap.png",
                 TexturePresets::Data};
  ogre_m.set("Material.K", glm::vec3{0.2f});
  ogre_m.set("Material.Shininess", 80.0f);
  ogre_m.set("Material.Alpha", 0.4f);
  ogre_m.set("BaseTex", &ogre_t);
  ogre_m.set("NormalMap", &ogre_n);
  ogre_m.set("HeightMap", &ogre_h);

  // Teapot
  // Model teapot{"assets/models/teapot.obj", MeshPresets::SurfacePatch};
  Mesh teapot{getTeapotPatches()};
  Material teapot_m{};
  teapot_m.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  teapot_m.set("Material.Shininess", 128.0f);
  teapot_m.set("Material.Alpha", 1.0f);
  teapot_m.set("BaseTex", &white);
  teapot_m.set("NormalMap", &gnormal);
  teapot_m.set("HeightMap", &white);

  // Dragon
  Model dragon{"assets/models/dragon.obj"};
  Material dragon_m{};
  dragon_m.set("Material.K", glm::vec3{0.0f, 0.8f, 0.2f});
  dragon_m.set("Material.Shininess", 128.0f);
  dragon_m.set("Material.Alpha", 0.4f);
  dragon_m.set("BaseTex", &white);
  dragon_m.set("NormalMap", &gnormal);
  dragon_m.set("HeightMap", &white);

  // Ground
  Mesh rect{getQuad(1.0f)};
  Material quad_m{};
  quad_m.set("Material.K", glm::vec3{0.21f});
  quad_m.set("Material.Shininess", 50.0f);
  quad_m.set("Material.Alpha", 1.0f);
  quad_m.set("BaseTex", &white);
  quad_m.set("NormalMap", &gnormal);
  quad_m.set("HeightMap", &white);

  // Point
  Mesh point{getPoint()};
  Material point_m{};
  point_m.set("BaseTex", &flower);

  // Curve Patch
  Mesh curve{getCurvePatch()};

  // Quad Patch
  Mesh quadPatch{getQuadPatch()};

  // Values
  double deltaTime{0.0};
  double lastTime{0.0};
  const float zeros[4]{0, 0, 0, 0};
  const float ones[4]{1, 1, 1, 1};
  glm::mat4 modelMatrix{glm::mat4(1.0f)};

  // Framebuffers
  Framebuffer hdrFBO{width, height, {TexturePresets::HDR}};
  Framebuffer brightPassFBO{width, height, {TexturePresets::HDR}};
  Framebuffer horizontalBlurFBO{width, height, {TexturePresets::HDR}};
  Framebuffer verticalBlurFBO{width, height, {TexturePresets::HDR}};
  Framebuffer logFBO{width, height, {TexturePresets::LogLuminance}};
  Framebuffer ssaoFBO{width, height, {TexturePresets::AoTarget}};
  Framebuffer ssaoBlurFBO{width, height, {TexturePresets::AoTarget}};
  Framebuffer oitFBO{
      width, height, {TexturePresets::OitAccum, TexturePresets::OitReveal}};

  // GBuffer
  GBuffer gbuffer{width, height};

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

    // Render the scene
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    surfaceDepthTessProgram.use();
    modelMatrix =
        glm::rotate(glm::mat4{1.0f}, glm::radians(-90.0f), glm::vec3{1, 0, 0});
    modelMatrix =
        glm::translate(glm::mat4{1.0f}, glm::vec3{0, 0, -4}) * modelMatrix;
    surfaceDepthTessProgram.setFrameUniforms(projectionMatrix, viewMatrix,
                                             modelMatrix);
    teapot_m.bind(surfaceDepthTessProgram);
    teapot.renderMesh();
    checkGL("after teapot draw");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
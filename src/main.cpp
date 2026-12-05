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
#include <random>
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
#include "noise_tex.hpp"
#include "random.hpp"
#include "scene_lights.hpp"
#include "skybox.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"
#include "window.hpp"

Texture buildOffsetTex(int size, int samplesU, int samplesV) {
  const int samples{samplesU * samplesV};
  std::vector<float> data(size * size * samples * 2);

  std::mt19937 gen{std::random_device{}()};
  std::uniform_real_distribution<float> jitter{-0.5f, 0.5f};

  for (int i{}; i < size; i++) {
    for (int j{}; j < size; j++) {
      for (int k{}; k < samples; k += 2) {
        int x1, y1, x2, y2;
        x1 = k % (samplesU);
        y1 = (samples - 1 - k) / samplesU;
        x2 = (k + 1) % samplesU;
        y2 = (samples - 1 - k - 1) / samplesU;

        glm::vec4 v;
        // Center on grid and jitter
        v.x = (x1 + 0.5f) + jitter(gen);
        v.y = (y1 + 0.5f) + jitter(gen);
        v.z = (x2 + 0.5f) + jitter(gen);
        v.w = (y2 + 0.5f) + jitter(gen);
        // Scale between 0 and 1
        v.x /= samplesU;
        v.y /= samplesV;
        v.z /= samplesU;
        v.w /= samplesV;
        // Wrap to disk
        int cell = ((k / 2) * size * size + j * size + i) * 4;
        data[cell + 0] = glm::sqrt(v.y) * glm::cos(glm::two_pi<float>() * v.x);
        data[cell + 1] = glm::sqrt(v.y) * glm::sin(glm::two_pi<float>() * v.x);
        data[cell + 2] = glm::sqrt(v.w) * glm::cos(glm::two_pi<float>() * v.z);
        data[cell + 3] = glm::sqrt(v.w) * glm::sin(glm::two_pi<float>() * v.z);
      }
    }
  }

  return Texture{size, size, samples / 2, data.data(),
                 TexturePresets::JitterTable};
}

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

  Texture offsetTex{buildOffsetTex(8, 4, 8)};

  lightingProgram.setLightConstants();
  lightingProgram.setUniform("Radius", 8.0f / 2048.0f);

  // Samplers
  lightingProgram.setUniform("PositionTex", 0);
  lightingProgram.setUniform("NormalTex", 1);
  lightingProgram.setUniform("ColorTex", 2);
  lightingProgram.setUniform("AoTex", 3);
  lightingProgram.setUniform("ShadowMap", 4);
  lightingProgram.setUniform("OffsetTex", 5);
  lightingProgram.setUniform("PointShadowMap", 6);
  lightingProgram.setUniform("NoiseTex", 7);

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

  // Samplers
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

  // Samplers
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

  // Samplers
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

  // Samplers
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

  // Samplers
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

  ssaoBlurProgram.setLightConstants();

  // Samplers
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

  // Samplers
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

  // Samplers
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

  wireframeProgram.setLightConstants();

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

  silhouetteProgram.setLightConstants();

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

  surfacetessProgram.setLightConstants();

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

  surfaceDepthTessProgram.setLightConstants();

  GLSLProgram shadowMapProgram;
  try {
    shadowMapProgram.compileShader("shaders/shadow.vert.glsl");
    shadowMapProgram.compileShader("shaders/shadow.frag.glsl");
    shadowMapProgram.link();
    shadowMapProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  Camera cam{glm::vec3{0.0f, 2.0f, 2.0f},
             glm::vec3{0.0f, 1.0f, 0.0f},
             -90.0f,
             0.0f,
             45.0f,
             3.5f,
             1.0f};

  // Stand-alone Textures
  Texture white{"assets/textures/other/white.png", TexturePresets::Diffuse};
  Texture gnormal{"assets/textures/normal/general_normal.png",
                  TexturePresets::Data};
  Texture flower{"assets/textures/diffuse/flower.png", TexturePresets::Diffuse};
  Texture noiseTexture{NoiseTex::generate2DTex()};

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
  Model teapot{"assets/models/teapot.obj"};
  // Mesh teapot{getTeapotPatches()};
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

  // quad and ground
  Mesh rect{getQuad(1.0f)};
  Mesh ground{getQuad(10.0)};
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
  const float groundY{0.0f}; // height of the teapot's base
  const glm::mat4 teapotMatrix{
      glm::translate(glm::mat4{1.0f}, glm::vec3{1.5f, 0.0f, -4.0f})};
  const glm::mat4 groundMatrix{
      glm::translate(glm::mat4{1.0f}, glm::vec3{1.5f, groundY, -4.0f}) *
      glm::rotate(glm::mat4{1.0f}, glm::radians(-90.0f),
                  glm::vec3{1.0f, 0.0f, 0.0f})};
  const glm::mat4 dragonMatrix{
      glm::translate(glm::mat4{1.0f}, glm::vec3{-1.5f, 0.0f, -4.0f})};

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
  Framebuffer pointShadowFBO{1024, 1024, {}, DepthKind::CubeTexture};
  Framebuffer spotShadowFBO{2048, 2048, {}, DepthKind::Texture};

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

    // Rendering skybox
    hdrFBO.use();
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glDepthMask(GL_FALSE); // skybox shouldn't write to depth buffer
    skyboxProgram.use();
    glm::mat4 skyView = glm::mat4(glm::mat3(viewMatrix));
    skyboxProgram.setUniform("MVP", projectionMatrix * skyView);
    skybox.bind_cubemap();
    skybox.m_mesh->renderMesh();
    checkGL("after skybox draw");
    glDepthMask(GL_TRUE);

    // Extract data to gbuffer
    gbuffer.use();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gbufferProgram.use();
    gbufferProgram.setCameraUniforms(projectionMatrix, viewMatrix);
    gbufferProgram.setObjectUniforms(projectionMatrix, viewMatrix,
                                     teapotMatrix);
    teapot_m.bind(gbufferProgram);
    teapot.renderModel();
    gbufferProgram.setObjectUniforms(projectionMatrix, viewMatrix,
                                     groundMatrix);
    quad_m.bind(gbufferProgram);
    ground.renderMesh();
    checkGL("after render to gbuffer");

    // SSAO
    ssaoFBO.use();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    ssaoProgram.use();
    ssaoProgram.setCameraUniforms(projectionMatrix, viewMatrix);
    gbuffer.bindPosition(0);
    gbuffer.bindNormal(1);
    randTexture.useTexture(2);
    rect.renderMesh();
    checkGL("after ssao");

    // SSAO blur
    ssaoBlurFBO.use();
    ssaoBlurProgram.use();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    ssaoBlurProgram.use();
    ssaoFBO.bindTexture(0, 0);
    rect.renderMesh();
    checkGL("after ssao blur");

    // Point shadow pass
    pointShadowFBO.use();
    shadowMapProgram.use();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    for (int face{}; face < 6; face++) {
      pointShadowFBO.selectDepthFace(face);
      glClear(GL_DEPTH_BUFFER_BIT);
      const glm::mat4 &vp{SceneLights::pointFaceViewProj()[face]};
      shadowMapProgram.setShadowUniforms(vp, teapotMatrix);
      teapot.renderModel();
      shadowMapProgram.setShadowUniforms(vp, groundMatrix);
      ground.renderMesh();
    }
    checkGL("after point shadow map");

    // Spotlight shadowmap pass
    spotShadowFBO.use();
    shadowMapProgram.use();
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    shadowMapProgram.setShadowUniforms(SceneLights::spotViewProj(),
                                       teapotMatrix);
    teapot.renderModel();
    shadowMapProgram.setShadowUniforms(SceneLights::spotViewProj(),
                                       groundMatrix);
    ground.renderMesh();
    checkGL("after spot shadow map");

    // Render the scene to hdr texture attachment
    hdrFBO.use();
    glDisable(GL_DEPTH_TEST);
    glCullFace(GL_BACK);
    lightingProgram.use();
    lightingProgram.setLightUniforms(viewMatrix);
    gbuffer.bindPosition(0);
    gbuffer.bindNormal(1);
    gbuffer.bindAlbedo(2);
    ssaoBlurFBO.bindTexture(0, 3);
    spotShadowFBO.bindDepthTexture(4);
    offsetTex.useTexture(5);
    pointShadowFBO.bindDepthTexture(6);
    noiseTexture.useTexture(7);
    rect.renderMesh();
    checkGL("after lighting");

    // // Transparent accumulation
    // gbuffer.blitDepthTo(oitFBO);
    // oitFBO.use();
    // glClearBufferfv(GL_COLOR, 0, zeros); // accumulation starts at 0
    // glClearBufferfv(GL_COLOR, 1, ones);  // revealage starts at 1
    // (fullyvisible) glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
    // glDisable(GL_CULL_FACE);
    // glEnable(GL_BLEND);
    // glBlendFunci(0, GL_ONE, GL_ONE);                  // sum
    // glBlendFunci(1, GL_ZERO, GL_ONE_MINUS_SRC_COLOR); // multiply by (1 -
    // alpha) transparentProgram.use();
    // transparentProgram.setCameraUniforms(projectionMatrix, viewMatrix);
    // transparentProgram.setLightUniforms(viewMatrix);
    // transparentProgram.setObjectUniforms(projectionMatrix, viewMatrix,
    //                                      dragonMatrix);
    // dragon_m.bind(transparentProgram);
    // dragon.renderModel();
    // checkGL("after oit accumulate");

    // // Composite over the lit scene
    // hdrFBO.use();
    // glDisable(GL_DEPTH_TEST);
    // glBlendFunc(GL_SRC_ALPHA,
    //             GL_ONE_MINUS_SRC_ALPHA); // resets both targets' funcs
    // compositeProgram.use();
    // oitFBO.bindTexture(0, 0);
    // oitFBO.bindTexture(1, 1);
    // rect.renderMesh();
    // checkGL("after oit composite");
    // glDisable(GL_BLEND);
    // glDepthMask(GL_TRUE);

    // Extract bright areas for blooming
    brightPassFBO.use();
    glClear(GL_COLOR_BUFFER_BIT);
    brightPassProgram.use();
    hdrFBO.bindTexture(0, 0);
    rect.renderMesh();
    checkGL("after bright collection");

    // Horizontal blur of brgith areas
    horizontalBlurFBO.use();
    glClear(GL_COLOR_BUFFER_BIT);
    blurProgram.use();
    blurProgram.setUniform("Direction", glm::vec2(1.0f, 0.0f));
    brightPassFBO.bindTexture(0, 0);
    rect.renderMesh();
    checkGL("after horizontal blur (bright areas)");

    // Vertical blur of brgith areas
    verticalBlurFBO.use();
    glClear(GL_COLOR_BUFFER_BIT);
    blurProgram.use();
    blurProgram.setUniform("Direction", glm::vec2(0.0f, 1.0f));
    horizontalBlurFBO.bindTexture(0, 0);
    rect.renderMesh();
    checkGL("after vertical blur (bright areas)");

    // Log(Luminance)
    logFBO.use();
    glClear(GL_COLOR_BUFFER_BIT);
    logLumProgram.use();
    hdrFBO.bindTexture(0, 0);
    rect.renderMesh();
    checkGL("after collecting log luminance");

    // Final pass
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    hdrProgram.use();
    hdrFBO.bindTexture(0, 0);
    logFBO.bindTexture(0, 1);
    glGenerateMipmap(GL_TEXTURE_2D); // Generating mimmaps for loglum texture
    verticalBlurFBO.bindTexture(0, 2);
    rect.renderMesh();
    checkGL("after tonemap");

    glEnable(GL_CULL_FACE);

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
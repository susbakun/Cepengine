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
#include "material.hpp"
#include "math.hpp"
#include "mesh.hpp"
#include "mesh_helpers.hpp"
#include "model.hpp"
#include "noise_tex.hpp"
#include "particle_data.hpp"
#include "particle_system.hpp"
#include "random.hpp"
#include "skybox.hpp"
#include "texture.hpp"
#include "texture_helpers.hpp"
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
  auto kern{build_kernel(kernelSize, rand)};

  int randomDirTextureSize{4};
  Texture randTexture{randDirTex(randomDirTextureSize, rand)};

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
                         glm::vec2(width, height) /
                             static_cast<float>(randomDirTextureSize));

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

  GLSLProgram skyProgram;
  try {
    skyProgram.compileShader("shaders/postp.vert.glsl");
    skyProgram.compileShader("shaders/sky.frag.glsl");
    skyProgram.link();
    skyProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  skyProgram.setUniform("NoiseTex", 0);

  GLSLProgram woodProgram;
  try {
    woodProgram.compileShader("shaders/postp.vert.glsl");
    woodProgram.compileShader("shaders/wood.frag.glsl");
    woodProgram.link();
    woodProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  woodProgram.setUniform("NoiseTex", 0);

  glm::mat4 slice{1.0f};
  slice = glm::rotate(slice, glm::radians(10.0f), glm::vec3(1.0, 0.0, 0.0));
  slice = glm::rotate(slice, glm::radians(-20.0f), glm::vec3(0.0, 0.0, 1.0));
  slice = glm::scale(slice, glm::vec3(40.0, 40.0, 1.0));
  slice = glm::translate(slice, glm::vec3(-0.35, -0.5, 2.0));
  woodProgram.setUniform("Slice", slice);

  GLSLProgram decayProgram;
  try {
    decayProgram.compileShader("shaders/base.vert.glsl");
    decayProgram.compileShader("shaders/decay.frag.glsl");
    decayProgram.link();
    decayProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  decayProgram.setUniform("LowThreshold", 0.45f);
  decayProgram.setUniform("HighThreshold", 0.65f);

  decayProgram.setUniform("NoiseTex", 3);

  GLSLProgram paintProgram;
  try {
    paintProgram.compileShader("shaders/base.vert.glsl");
    paintProgram.compileShader("shaders/paint.frag.glsl");
    paintProgram.link();
    paintProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  paintProgram.setUniform("NoiseTex", 3);

  GLSLProgram nightvisionProgram;
  try {
    nightvisionProgram.compileShader("shaders/postp.vert.glsl");
    nightvisionProgram.compileShader("shaders/nightvision.frag.glsl");
    nightvisionProgram.link();
    nightvisionProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  // Samplers
  nightvisionProgram.setUniform("RenderTex", 0);
  nightvisionProgram.setUniform("NoiseTex", 1);

  nightvisionProgram.setUniform("Width", width);
  nightvisionProgram.setUniform("Height", height);
  nightvisionProgram.setUniform("Radius", width / 3.5f);

  GLSLProgram phongProgram;
  try {
    phongProgram.compileShader("shaders/base.vert.glsl");
    phongProgram.compileShader("shaders/phong.frag.glsl");
    phongProgram.link();
    phongProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  GLSLProgram waveProgram;
  try {
    waveProgram.compileShader("shaders/wave.vert.glsl");
    waveProgram.compileShader("shaders/phong.frag.glsl");
    waveProgram.link();
    waveProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  GLSLProgram fountainUpdateProgram;
  try {
    fountainUpdateProgram.compileShader(
        "shaders/basic_particle_update.vert.glsl");
    fountainUpdateProgram.setFeedbackVaryings({
        "Position",
        "Velocity",
        "Age",
    });
    fountainUpdateProgram.link();
    fountainUpdateProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  fountainUpdateProgram.setUniform("ParticleLifetime", 3.0f);
  fountainUpdateProgram.setUniform("Accel", glm::vec3{0.0f, -0.5f, 0.0f});
  // For fountain we don't want particles to scatter (no offset needed)
  fountainUpdateProgram.setUniform("SpawnRadius", 0.0f);

  GLSLProgram fountainRenderProgram;
  try {
    fountainRenderProgram.compileShader("shaders/fountain_render.vert.glsl");
    fountainRenderProgram.compileShader("shaders/fountain_render.frag.glsl");
    fountainRenderProgram.link();
    fountainRenderProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  fountainRenderProgram.setUniform("ParticleLifetime",
                                   3.0f); // same value as the update program
  fountainRenderProgram.setUniform("ParticleSize", 0.05f);

  // Samplers
  fountainRenderProgram.setUniform("BaseTex", 0);

  GLSLProgram fireUpdateProgram;
  try {
    fireUpdateProgram.compileShader("shaders/basic_particle_update.vert.glsl");
    fireUpdateProgram.setFeedbackVaryings({
        "Position",
        "Velocity",
        "Age",
    });
    fireUpdateProgram.link();
    fireUpdateProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  fireUpdateProgram.setUniform("ParticleLifetime", 3.0f);
  fireUpdateProgram.setUniform("Accel", glm::vec3{0.0f, 0.1f, 0.0f});
  fireUpdateProgram.setUniform("SpawnRadius", 1.5f);

  GLSLProgram fireRenderProgram;
  try {
    fireRenderProgram.compileShader("shaders/fire_render.vert.glsl");
    fireRenderProgram.compileShader("shaders/fire_render.frag.glsl");
    fireRenderProgram.link();
    fireRenderProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  fireRenderProgram.setUniform("ParticleLifetime",
                               3.0f); // same value as the update program
  fireRenderProgram.setUniform("ParticleSize", 0.4f);

  // Samplers
  fireRenderProgram.setUniform("BaseTex", 0);

  GLSLProgram smokeUpdateProgram;
  try {
    smokeUpdateProgram.compileShader("shaders/basic_particle_update.vert.glsl");
    smokeUpdateProgram.setFeedbackVaryings({
        "Position",
        "Velocity",
        "Age",
    });
    smokeUpdateProgram.link();
    smokeUpdateProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  smokeUpdateProgram.setUniform("ParticleLifetime", 5.0f);
  smokeUpdateProgram.setUniform("Accel", glm::vec3{0.0f, 0.1f, 0.0f});
  smokeUpdateProgram.setUniform("SpawnRadius", 1.5f);

  GLSLProgram smokeRenderProgram;
  try {
    smokeRenderProgram.compileShader("shaders/smoke_render.vert.glsl");
    smokeRenderProgram.compileShader("shaders/smoke_render.frag.glsl");
    smokeRenderProgram.link();
    smokeRenderProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }
  smokeRenderProgram.setUniform("ParticleLifetime",
                                5.0f); // same value as the update program
  // Samplers
  smokeRenderProgram.setUniform("BaseTex", 0);

  GLSLProgram instancedParticleUpdateProgram;
  try {
    instancedParticleUpdateProgram.compileShader(
        "shaders/instanced_particle_update.vert.glsl");
    instancedParticleUpdateProgram.setFeedbackVaryings(
        {"Position", "Velocity", "Age", "Rotation"});
    instancedParticleUpdateProgram.link();
    instancedParticleUpdateProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  instancedParticleUpdateProgram.setUniform("ParticleLifetime", 3.0f);

  GLSLProgram instancedParticleRenderProgram;
  try {
    instancedParticleRenderProgram.compileShader(
        "shaders/instanced_particle_render.vert.glsl");
    instancedParticleRenderProgram.compileShader(
        "shaders/instanced_particle_render.frag.glsl");
    instancedParticleRenderProgram.link();
    instancedParticleRenderProgram.use();
  } catch (GLSLProgramException &e) {
    std::cerr << e.what() << "\n";
    exit(EXIT_FAILURE);
  }

  instancedParticleRenderProgram.setUniform(
      "ParticleLifetime",
      10.5f); // same value as the update program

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
  Texture noiseTexture{NoiseTex::generate2DTex(200.0f, 0.5f, 512, 512, true)};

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
  Mesh particleQuad{getQuad(0.5f)};
  Mesh ground{getQuad(10.0)};
  Material quad_m{};
  quad_m.set("Material.K", glm::vec3{0.21f});
  quad_m.set("Material.Shininess", 50.0f);
  quad_m.set("Material.Alpha", 1.0f);
  quad_m.set("BaseTex", &white);
  quad_m.set("NormalMap", &gnormal);
  quad_m.set("HeightMap", &white);

  // Plane
  Mesh plane{getPlane(10.0f, 10.0f, 200, 200)};
  Material plane_m{};
  plane_m.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  plane_m.set("Material.Shininess", 128.0f);
  plane_m.set("Material.Alpha", 1.0f);
  plane_m.set("BaseTex", &white);
  plane_m.set("NormalMap", &gnormal);
  plane_m.set("HeightMap", &white);

  // Point
  Mesh point{getPoint()};
  Material point_m{};
  point_m.set("BaseTex", &flower);

  // Curve Patch
  Mesh curve{getCurvePatch()};

  // Quad Patch
  Mesh quadPatch{getQuadPatch()};

  // Fountain Particles
  const glm::mat3 fountainEmitterBasis{
      makeArbitraryBasis(glm::vec3{-1.0f, 2.0f, 0.0f})};
  ParticleSystem fountainParticles{
      Particle::make(10000, 3.0f, fountainEmitterBasis)};
  Material fountain_m{};
  Texture fountain_diffuse{"assets/textures/diffuse/bluewater.png",
                           TexturePresets::Diffuse};
  fountain_m.set("BaseTex", &fountain_diffuse);

  // Teapot Particles
  const glm::mat3 teapotEmitterBasis{
      makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f})};
  ParticleSystem teapotParticles{
      Particle::make(100, 10.5f, teapotEmitterBasis)};

  // Fire Particles
  const glm::mat3 fireEmitterBasis{
      makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f})};
  ParticleSystem fireParticles{Particle::make(3000, 3.0f, fireEmitterBasis)};
  Material fire_m{};
  Texture fire_diffuse{"assets/textures/diffuse/fire.png",
                       TexturePresets::Diffuse};
  fire_m.set("BaseTex", &fire_diffuse);

  // Smoke Particles
  const glm::mat3 smokeEmitterBasis{
      makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f})};
  ParticleSystem smokeParticles{Particle::make(3000, 10.0f, smokeEmitterBasis)};
  Material smoke_m{};
  Texture smoke_diffuse{"assets/textures/diffuse/smoke.png",
                        TexturePresets::Diffuse};
  smoke_m.set("BaseTex", &smoke_diffuse);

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
  const glm::mat4 emitterMatrix{
      glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -4.0f})};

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

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    smokeUpdateProgram.use();
    smokeUpdateProgram.setUniform(
        "DeltaT", std::min(static_cast<float>(deltaTime), 0.05f));
    smokeParticles.update();
    checkGL("After particles update");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE); // particles must not hide each other

    smokeRenderProgram.use();
    smokeRenderProgram.setCameraUniforms(projectionMatrix, viewMatrix);
    smokeRenderProgram.setObjectUniforms(projectionMatrix, viewMatrix,
                                         emitterMatrix);
    smoke_m.bind(smokeRenderProgram);
    smokeParticles.render(particleQuad);
    checkGL("After particles render");

    mainWindow.swapBuffers();

    glBindVertexArray(0);
  }

  return EXIT_SUCCESS;
}
#pragma once

#include "animator.hpp"
#include "assets.hpp"
#include "frame_context.hpp"
#include "framebuffer.hpp"
#include "gbuffer.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "math.hpp"
#include "mesh.hpp"
#include "particle_data.hpp"
#include "particle_system.hpp"
#include "scene_lights.hpp"
#include "skybox.hpp"
#include "transform.hpp"

#include <functional>
#include <glm/gtc/matrix_transform.hpp>
#include <optional>
#include <vector>

struct Drawable {
  std::function<void(GLSLProgram &shader)> draw;
  Material *material;
  Transform transform;
  Animator *animator{nullptr};
  std::optional<std::size_t> physicsId{std::nullopt};
  glm::vec3 centerOffset{0.0f};
};

namespace {
constexpr int randomDirTextureSize{4};
constexpr int kernelSize{64};
const int shadowLights{
    std::min<int>(SceneLights::kMaxShadowLights, SceneLights::pLights.size())};

constexpr glm::vec3 rainEmitterPos{glm::vec3{0.0f, 12.0f, 0.0f}};

constexpr float waveSpeed{0.03f};
} // namespace

class DeferredRenderer {
public:
  DeferredRenderer(int width, int height, Assets &assets);

  void render(const FrameContext &f, const std::vector<Drawable> &opaque,
              const std::vector<Drawable> &transparent = {},
              const std::vector<Drawable> &water = {}, bool is_raining = false);

private:
  Assets &m_a;
  int m_width, m_height;

  bool m_pointShadowsDirty{true}; // We only need to update the point light
  // shadow maps when something's changed

  void refractionPass();
  void reflectionPass(const FrameContext &f,
                      const std::vector<Drawable> &opaque,
                      const std::vector<Drawable> &transparent);
  void skyPass(const FrameContext &f);
  void geometryPass(const FrameContext &f, const std::vector<Drawable> &opaque);
  void ssaoPass(const FrameContext &f);
  void shadowPass(const std::vector<Drawable> &opaque, const FrameContext &f);
  void lightingPass(const FrameContext &f);
  void emissivePass(const FrameContext &f);
  void transparencyPass(const FrameContext &f,
                        const std::vector<Drawable> &opaque);
  void rainPass(const FrameContext &f);
  void waterPass(const FrameContext &f, const std::vector<Drawable> &water);
  void bloomPass();
  void tonemapPass();
  void textPass(const FrameContext &f);

  // Framebuffers
  Framebuffer m_hdrFBO;
  Framebuffer m_brightPassFBO;
  Framebuffer m_horizontalBlurFBO;
  Framebuffer m_verticalBlurFBO;
  Framebuffer m_logFBO;
  Framebuffer m_ssaoFBO;
  Framebuffer m_ssaoBlurFBO;
  Framebuffer m_oitFBO;
  Framebuffer m_pointShadowFBO{
      1024,
      1024,
      {},
      DepthKind::CubeArrayTexture,
      SceneLights::kMaxShadowLights * 6,
  };
  Framebuffer m_spotShadowFBO{2048, 2048, {}, DepthKind::Texture};
  Framebuffer m_reflectionFBO;
  Framebuffer m_refractionFBO;
  GBuffer m_gbuffer;

  // Textures, kernels and skybox
  Texture m_noiseTex;  // SSAO random directions
  Texture m_offsetTex; // soft-shadow jitter table
  Skybox m_skybox{"assets/textures/skybox/mountain", ".jpg"};
  std::vector<float> m_kern;

  float m_moveFactor{0.0f};

  // Programs
  GLSLProgram m_skyboxProgram{
      {"shaders/skybox.vert.glsl", "shaders/skybox.frag.glsl"}};
  GLSLProgram m_gbufferProgram{
      {"shaders/gbuffer.vert.glsl", "shaders/gbuffer.frag.glsl"}};
  GLSLProgram m_ssaoProgram{
      {"shaders/postp.vert.glsl", "shaders/ssao.frag.glsl"}};
  GLSLProgram m_ssaoBlurProgram{
      {"shaders/postp.vert.glsl", "shaders/ssao_blur.frag.glsl"}};
  GLSLProgram m_shadowProgram{
      {"shaders/shadow.vert.glsl", "shaders/shadow.frag.glsl"}};
  GLSLProgram m_lightingProgram{{
      "shaders/postp.vert.glsl",
      "shaders/lighting.frag.glsl",
      "shaders/common/shade.frag.glsl",
      "shaders/common/shadow.frag.glsl",
  }};
  GLSLProgram m_emissiveProgram{{
      "shaders/gbuffer.vert.glsl",
      "shaders/emissive.frag.glsl",
      "shaders/common/shade.frag.glsl",
      "shaders/common/no_shadow.frag.glsl",
  }};
  GLSLProgram m_brightProgram{
      {"shaders/postp.vert.glsl", "shaders/brightpass.frag.glsl"}};
  GLSLProgram m_blurProgram{
      {"shaders/postp.vert.glsl", "shaders/blur.frag.glsl"}};
  GLSLProgram m_logLumProgram{
      {"shaders/postp.vert.glsl", "shaders/loglum.frag.glsl"}};
  GLSLProgram m_tonemapProgram{
      {"shaders/postp.vert.glsl", "shaders/tonemap.frag.glsl"}};
  GLSLProgram m_transparentProgram{{
      "shaders/gbuffer.vert.glsl",
      "shaders/transparent.frag.glsl",
      "shaders/common/shade.frag.glsl",
      "shaders/common/shadow.frag.glsl",
  }};
  GLSLProgram m_compositeProgram{
      {"shaders/postp.vert.glsl", "shaders/oit_composite.frag.glsl"}};
  GLSLProgram m_waterProgram{{
      "shaders/water.vert.glsl",
      "shaders/water.frag.glsl",
      "shaders/common/shade.frag.glsl",
      "shaders/common/shadow.frag.glsl",
  }};

  // Noise programs
  GLSLProgram m_woodProgram{
      {"shaders/postp.vert.glsl", "shaders/wood.frag.glsl"}};
  GLSLProgram m_decayProgram{
      {"shaders/base.vert.glsl", "shaders/decay.frag.glsl"}};
  GLSLProgram m_paintProgram{
      {"shaders/base.vert.glsl", "shaders/paint.frag.glsl"}};
  GLSLProgram m_nightvisionProgram{
      {"shaders/postp.vert.glsl", "shaders/nightvision.frag.glsl"}};

  // Particles
  GLSLProgram m_rainUpdate{{"shaders/basic_particle_update.vert.glsl"},
                           {"Position", "Velocity", "Age"}};
  GLSLProgram m_rainRender{
      {"shaders/rain_render.vert.glsl", "shaders/rain_render.frag.glsl"}};
  ParticleSystem m_rain{Particle::make(
      6000, 3.0f, makeArbitraryBasis(glm::vec3{0.0f, -1.0f, 0.0f}),
      {.minSpeed = 8.0f, .maxSpeed = 11.0f})};
};

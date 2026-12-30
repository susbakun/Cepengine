#include "deferred_renderer.hpp"
#include "check.hpp"
#include "constants.hpp"
#include "math.hpp"
#include "scene_lights.hpp"
#include "texture_helpers.hpp"
#include "texture_presets.hpp"
#include <cmath>
#include <format>

DeferredRenderer::DeferredRenderer(int width, int height, Assets &assets)
    : m_width{width}, m_height{height}, m_a{assets},
      m_hdrFBO{width, height, {TexturePresets::HDR}},
      m_brightPassFBO{width / 4, height / 4, {TexturePresets::HDR}},
      m_horizontalBlurFBO{width / 4, height / 4, {TexturePresets::HDR}},
      m_verticalBlurFBO{width / 4, height / 4, {TexturePresets::HDR}},
      m_logFBO{width, height, {TexturePresets::LogLuminance}},
      m_ssaoFBO{width, height, {TexturePresets::AoTarget}},
      m_ssaoBlurFBO{width, height, {TexturePresets::AoTarget}},
      m_oitFBO{
          width, height, {TexturePresets::OitAccum, TexturePresets::OitReveal}},
      m_reflectionFBO{width / 4, height / 4, {TexturePresets::WaterColor}},
      m_refractionFBO{
          width * 3 / 4,
          height * 3 / 4,
          {TexturePresets::WaterColor},
          DepthKind::Texture,
      },
      m_gbuffer{width, height},
      m_noiseTex{randDirTex(randomDirTextureSize, assets.rand)},
      m_offsetTex{buildOffsetTex(8, 4, 8)},
      m_kern{build_kernel(kernelSize, assets.rand)} {

  m_lightingProgram.use();
  m_lightingProgram.setLightConstants();
  m_lightingProgram.setUniform("Radius", 8.0f / 2048.0f);
  m_lightingProgram.setUniform("PositionTex", 0);
  m_lightingProgram.setUniform("NormalTex", 1);
  m_lightingProgram.setUniform("ColorTex", 2);
  m_lightingProgram.setUniform("AoTex", 3);
  m_lightingProgram.setUniform("SpotShadowMap", 4);
  m_lightingProgram.setUniform("OffsetTex", 5);
  m_lightingProgram.setUniform("PointShadowMap", 6);
  m_lightingProgram.setUniform("SpecTex", 7);

  m_emissiveProgram.use();
  m_emissiveProgram.setLightConstants();
  m_emissiveProgram.setUniform("GlowMinY", 2.8f);
  m_emissiveProgram.setUniform("GlowMaxY", 5.0f);

  m_gbufferProgram.use();
  m_gbufferProgram.setUniform("BaseTex", 0);
  m_gbufferProgram.setUniform("NormalMap", 1);
  m_gbufferProgram.setUniform("HeightMap", 2);
  m_gbufferProgram.setUniform("SpecularMap", 3);

  // Postprocess
  m_brightProgram.use();
  m_brightProgram.setUniform("RenderTex", 0);
  m_brightProgram.setUniform("LumThresh", 1.7f);

  m_blurProgram.use();
  std::array<float, 10> weights{};
  float sigma2{25.0f};
  weights[0] = gauss(0, sigma2);
  float sum{weights[0]};
  for (int i{1}; i < 10; i++) {
    weights[i] = gauss(i, sigma2);
    sum += 2 * weights[i];
  }
  // Normalize the weights and set the uniform
  for (int i{}; i < 10; i++) {
    const auto uniformName{std::format("Weight[{}]", i)};
    m_blurProgram.setUniform(uniformName, weights[i] / sum);
  }
  m_blurProgram.setUniform("RenderTex", 0);

  m_logLumProgram.use();
  m_logLumProgram.setUniform("RenderTex", 0);

  m_tonemapProgram.use();
  const int maxLevel{
      static_cast<int>(std::floor(std::log2(std::max(width, height))))};
  m_tonemapProgram.setUniform("MaxLevel", maxLevel);
  m_tonemapProgram.setUniform("RenderTex", 0);
  m_tonemapProgram.setUniform("LogLumTex", 1);
  m_tonemapProgram.setUniform("BlurTex", 2);
  //////////////////////////////////////////////////////////////////////////////

  m_ssaoProgram.use();
  m_ssaoProgram.setUniform("PositionTex", 0);
  m_ssaoProgram.setUniform("NormalTex", 1);
  m_ssaoProgram.setUniform("NoiseTex", 2);
  for (int i{}; i < kernelSize; i++) {
    m_ssaoProgram.setUniform(
        std::format("SampleKernel[{}]", i),
        glm::vec3{m_kern[i * 3], m_kern[i * 3 + 1], m_kern[i * 3 + 2]});
  }
  m_ssaoProgram.setUniform("NoiseScale",
                           glm::vec2(width, height) /
                               static_cast<float>(randomDirTextureSize));

  m_ssaoBlurProgram.use();
  m_ssaoBlurProgram.setUniform("AoTex", 0);

  // Order independent transparency
  m_transparentProgram.use();
  m_transparentProgram.setLightConstants();
  m_transparentProgram.setUniform("BaseTex", 0);
  m_transparentProgram.setUniform("NormalMap", 1);
  m_transparentProgram.setUniform("AoTex", 2);
  m_transparentProgram.setUniform("SpotShadowMap", 4);
  m_transparentProgram.setUniform("OffsetTex", 5);
  m_transparentProgram.setUniform("PointShadowMap", 6);
  m_transparentProgram.setUniform("Radius", 8.0f / 2048.0f); // same as lighting

  m_compositeProgram.use();
  m_compositeProgram.setUniform("AccumTex", 0);
  m_compositeProgram.setUniform("RevealTex", 1);
  ////////////////////////////////////////////////////////

  // Noise programs
  m_woodProgram.use();
  m_woodProgram.setUniform("NoiseTex", 0);
  glm::mat4 slice{1.0f};
  slice = glm::rotate(slice, glm::radians(10.0f), glm::vec3(1.0, 0.0, 0.0));
  slice = glm::rotate(slice, glm::radians(-20.0f), glm::vec3(0.0, 0.0, 1.0));
  slice = glm::scale(slice, glm::vec3(40.0, 40.0, 1.0));
  slice = glm::translate(slice, glm::vec3(-0.35, -0.5, 2.0));
  m_woodProgram.setUniform("Slice", slice);

  m_decayProgram.use();
  m_decayProgram.setUniform("LowThreshold", 0.45f);
  m_decayProgram.setUniform("HighThreshold", 0.65f);
  m_decayProgram.setUniform("NoiseTex", 3);

  m_paintProgram.use();
  m_paintProgram.setUniform("NoiseTex", 3);

  m_nightvisionProgram.use();
  m_nightvisionProgram.setUniform("RenderTex", 0);
  m_nightvisionProgram.setUniform("NoiseTex", 1);
  m_nightvisionProgram.setUniform("Width", width);
  m_nightvisionProgram.setUniform("Height", height);
  m_nightvisionProgram.setUniform("Radius", width / 3.5f);

  m_rainUpdate.use();
  m_rainUpdate.setUniform("ParticleLifetime", 3.0f);
  m_rainUpdate.setUniform("Accel", glm::vec3{0.5f, -9.81f, 0.5f});
  m_rainUpdate.setUniform("SpawnRadius", 20.0f);
  m_rainRender.use();
  m_rainRender.setUniform("ParticleLifetime", 3.0f);
  m_rainRender.setUniform("ParticleSize", 0.5f);

  m_waterProgram.use();
  m_waterProgram.setLightConstants();
  m_waterProgram.setUniform("Radius", 8.0f / 2048.0f);
  m_waterProgram.setUniform("ReflectTex", 1); // 0 for NormalMap
  m_waterProgram.setUniform("RefractTex", 2);
  m_waterProgram.setUniform("DuDvMap", 3);
  m_waterProgram.setUniform("AoTex", 4);
  m_waterProgram.setUniform("SpotShadowMap", 5);
  m_waterProgram.setUniform("OffsetTex", 6);
  m_waterProgram.setUniform("PointShadowMap", 7);
  m_waterProgram.setUniform("DepthMap", 8);
}

void DeferredRenderer::render(const FrameContext &f,
                              const std::vector<Drawable> &opaque,
                              const std::vector<Drawable> &transparent,
                              const std::vector<Drawable> &water,
                              bool is_raining) {
  if (!water.empty())
    reflectionPass(f, opaque, transparent);

  skyPass(f);
  geometryPass(f, opaque);
  ssaoPass(f);
  lightingPass(f);

  m_gbuffer.blitDepthTo(m_hdrFBO);
  m_hdrFBO.use();
  emissivePass(f);

  if (!transparent.empty())
    transparencyPass(f, transparent);

  shadowPass(opaque, f);

  if (!water.empty()) {
    refractionPass();
    waterPass(f, water);
  }

  if (is_raining)
    rainPass(f);

  bloomPass();
  tonemapPass();

  textPass(f);
}

void DeferredRenderer::refractionPass() {
  m_hdrFBO.blitColorTo(m_refractionFBO);
  m_hdrFBO.blitDepthTo(m_refractionFBO);
  m_hdrFBO.use();
}

void DeferredRenderer::reflectionPass(
    const FrameContext &f, const std::vector<Drawable> &opaque,
    const std::vector<Drawable> &transparent) {
  FrameContext r{f};
  r.cc.pos.y = 2.0f * 0.5f - f.cc.pos.y;
  r.cc.front.y = -f.cc.front.y;
  r.cc.up = {-f.cc.up.x, f.cc.up.y, -f.cc.up.z};
  r.cc.view = glm::lookAt(r.cc.pos, r.cc.pos + r.cc.front, r.cc.up);

  skyPass(r);
  m_gbufferProgram.use();
  m_gbufferProgram.setUniform("ClipPlane", glm::vec4{0, 1, 0, -0.5f});
  glEnable(GL_CLIP_DISTANCE0);
  geometryPass(r, opaque);
  glDisable(GL_CLIP_DISTANCE0);
  ssaoPass(r);
  lightingPass(r);
  glEnable(GL_CLIP_DISTANCE0);
  transparencyPass(r, transparent);
  glDisable(GL_CLIP_DISTANCE0);

  m_hdrFBO.blitColorTo(m_reflectionFBO);
}

void DeferredRenderer::skyPass(const FrameContext &f) {
  m_hdrFBO.use();
  glClear(GL_COLOR_BUFFER_BIT |
          GL_DEPTH_BUFFER_BIT); // clear first: the mask is on
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  m_skyboxProgram.use();
  m_skyboxProgram.setUniform("MVP",
                             f.cc.proj * glm::mat4(glm::mat3(f.cc.view)));
  m_skybox.bind_cubemap();
  m_skybox.m_mesh->renderMesh();
  checkGL("After skybox render");
  glDepthMask(GL_TRUE);
}

void DeferredRenderer::geometryPass(const FrameContext &f,
                                    const std::vector<Drawable> &opaque) {
  m_gbuffer.use();
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  m_gbufferProgram.use();
  m_gbufferProgram.setCameraUniforms(f);
  for (const auto &d : opaque) {
    m_gbufferProgram.setObjectUniforms(f, d.transform.getMatrix());
    if (d.material) {
      d.material->bind(m_gbufferProgram);
    }
    if (d.animator) {
      d.animator->use(m_gbufferProgram);
    }
    d.draw(m_gbufferProgram);
  }

  checkGL("After gbuffer pass");
}

void DeferredRenderer::ssaoPass(const FrameContext &f) {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  m_ssaoFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_ssaoProgram.use();
  m_ssaoProgram.setCameraUniforms(f);
  m_gbuffer.bindPosition(0);
  m_gbuffer.bindNormal(1);
  m_noiseTex.useTexture(2);
  m_a.rect.renderMesh();
  checkGL("after ssao pass");

  m_ssaoBlurFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_ssaoBlurProgram.use();
  m_ssaoFBO.bindTexture(0, 0);
  m_a.rect.renderMesh();
  checkGL("after ssao blur");
}

void DeferredRenderer::shadowPass(const std::vector<Drawable> &opaque,
                                  const FrameContext &f) {
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_FRONT);
  m_shadowProgram.use();

  if (SceneLights::spLight.isEnabled) {
    m_spotShadowFBO.use();
    glClear(GL_DEPTH_BUFFER_BIT);
    for (const auto &d : opaque) {
      if (d.animator) {
        d.animator->use(m_shadowProgram);
      }
      m_shadowProgram.setShadowUniforms(SceneLights::spotViewProj(f.cc.up),
                                        d.transform.getMatrix());
      d.draw(m_shadowProgram);
    }
    checkGL("After spot shadow pass");
  }

  if (m_pointShadowsDirty) {
    m_pointShadowFBO.use();
    for (int l{}; l < shadowLights; l++) {
      for (int face{}; face < 6; face++) {
        m_pointShadowFBO.selectDepthLayer(l * 6 + face);
        glClear(GL_DEPTH_BUFFER_BIT);
        const glm::mat4 &vp{SceneLights::pointFaceViewProj(l)[face]};
        for (const auto &d : opaque) {
          m_shadowProgram.setShadowUniforms(vp, d.transform.getMatrix());
          if (d.animator) {
            d.animator->use(m_shadowProgram);
          }
          d.draw(m_shadowProgram);
        }
        checkGL("After point shadow pass");
      }
    }
    m_pointShadowsDirty = true;
  }
  glCullFace(GL_BACK);
}

void DeferredRenderer::lightingPass(const FrameContext &f) {
  m_hdrFBO.use(); // no clear: the sky is already in it
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  m_lightingProgram.use();
  m_lightingProgram.setLightUniforms(f);
  m_gbuffer.bindPosition(0);
  m_gbuffer.bindNormal(1);
  m_gbuffer.bindAlbedo(2);
  m_ssaoBlurFBO.bindTexture(0, 3);
  m_spotShadowFBO.bindDepthTexture(4);
  m_offsetTex.useTexture(5);
  m_pointShadowFBO.bindDepthTexture(6);
  m_gbuffer.bindSpecular(7);
  m_a.rect.renderMesh();
  checkGL("After light pass");
}

void DeferredRenderer::emissivePass(const FrameContext &f) {
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glDisable(GL_BLEND);

  m_emissiveProgram.use();
  m_emissiveProgram.setCameraUniforms(f);
  m_emissiveProgram.setLightUniforms(f);
  for (const auto &l : SceneLights::pLights) {
    const glm::mat4 m{glm::translate(glm::mat4{1.0f}, l.pos) *
                      glm::rotate(glm::mat4{1.0f}, glm::radians(180.0f),
                                  glm::vec3{0.0f, 0.0f, 1.0f}) *
                      glm::scale(glm::mat4{1.0f}, glm::vec3{0.07f})};
    m_emissiveProgram.setObjectUniforms(f, m);
    m_emissiveProgram.setUniform("Glow", l.properties.Ld * 7.0f);
    m_a.bulb.renderModel(m_emissiveProgram);
  }
  checkGL("After draw bulb");
}

void DeferredRenderer::transparencyPass(
    const FrameContext &f, const std::vector<Drawable> &transparent) {
  // Accumulate: test against opaque depth, but don't write it
  m_gbuffer.blitDepthTo(m_oitFBO);
  m_oitFBO.use();
  const GLfloat zero[]{0.0f, 0.0f, 0.0f, 0.0f};
  const GLfloat one[]{1.0f, 1.0f, 1.0f, 1.0f};
  glClearBufferfv(GL_COLOR, 0, zero); // accum
  glClearBufferfv(GL_COLOR, 1, one);  // reveal

  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunci(0, GL_ONE, GL_ONE);
  glBlendFunci(1, GL_ZERO, GL_ONE_MINUS_SRC_COLOR);

  m_transparentProgram.use();
  m_transparentProgram.setCameraUniforms(f);
  m_transparentProgram.setLightUniforms(f);
  m_ssaoBlurFBO.bindTexture(0, 2);
  m_spotShadowFBO.bindDepthTexture(4);
  m_offsetTex.useTexture(5);
  m_pointShadowFBO.bindDepthTexture(6);
  for (const auto &d : transparent) {
    m_transparentProgram.setObjectUniforms(f, d.transform.getMatrix());
    if (d.material)
      d.material->bind(m_transparentProgram);
    d.draw(m_transparentProgram);
  }
  checkGL("After transparent pass");

  // Composite over the lit opaque image
  m_hdrFBO.use();
  glDisable(GL_DEPTH_TEST);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  m_compositeProgram.use();
  m_oitFBO.bindTexture(0, 0);
  m_oitFBO.bindTexture(1, 1);
  m_a.rect.renderMesh();

  glDisable(GL_BLEND);
  glDepthMask(GL_TRUE);
  checkGL("After OIT composite");
}

void DeferredRenderer::rainPass(const FrameContext &f) {
  // Update phase
  m_rainUpdate.use();
  m_rainUpdate.setUniform("DeltaT", f.dt);
  m_rainUpdate.setUniform("Emitter", f.cc.pos + rainEmitterPos);
  m_rain.update();
  /////////////////////////////////////

  auto blend{glIsEnabled(GL_BLEND)};

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);

  // Render phase
  m_rainRender.use();
  m_rainRender.setCameraUniforms(f);
  m_rainRender.setObjectUniforms(f, Constants::identityMatrix);
  m_rain.render(m_a.particleQuad, m_rainRender);
  checkGL("After rain render");
  /////////////////////////////////////

  glDepthMask(GL_TRUE);

  if (!blend)
    glDisable(GL_BLEND);
}

void DeferredRenderer::waterPass(const FrameContext &f,
                                 const std::vector<Drawable> &water) {

  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glEnable(GL_BLEND);
  glDisable(GL_CULL_FACE);

  m_moveFactor += waveSpeed * f.dt;
  m_moveFactor = std::fmod(m_moveFactor, 1.0f);

  m_waterProgram.use();
  for (const auto &water : water) {
    m_waterProgram.setCameraUniforms(f);
    m_waterProgram.setObjectUniforms(f, water.transform.getMatrix());
    m_waterProgram.setLightUniforms(f);
    water.material->bind(m_waterProgram);
    m_reflectionFBO.bindTexture(0, 1);
    m_refractionFBO.bindTexture(0, 2);
    m_a.dudvTexture->useTexture(3);
    m_ssaoBlurFBO.bindTexture(0, 4);
    m_spotShadowFBO.bindDepthTexture(5);
    m_offsetTex.useTexture(6);
    m_pointShadowFBO.bindDepthTexture(7);
    m_refractionFBO.bindDepthTexture(8);
    m_waterProgram.setUniform("MoveFactor", m_moveFactor);
    water.draw(m_waterProgram);
  }
  checkGL("After water pass");

  glDisable(GL_BLEND);
}

void DeferredRenderer::bloomPass() {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  m_brightPassFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_brightProgram.use();
  m_hdrFBO.bindTexture(0, 0);
  m_a.rect.renderMesh();
  checkGL("After bright pass");

  m_horizontalBlurFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_blurProgram.use();
  m_blurProgram.setUniform("Direction", glm::vec2{1.0f, 0.0f});
  m_brightPassFBO.bindTexture(0, 0);
  m_a.rect.renderMesh();
  checkGL("After horizontal pass");

  m_verticalBlurFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_blurProgram.setUniform("Direction", glm::vec2{0.0f, 1.0f});
  m_horizontalBlurFBO.bindTexture(0, 0);
  m_a.rect.renderMesh();
  checkGL("After vertical blur pass");

  m_logFBO.use();
  glClear(GL_COLOR_BUFFER_BIT);
  m_logLumProgram.use();
  m_hdrFBO.bindTexture(0, 0);
  m_a.rect.renderMesh();
  checkGL("After log lum pass");
  m_logFBO.generateMipmaps(0);
}

void DeferredRenderer::tonemapPass() {
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(0, 0, m_width, m_height);
  glDisable(GL_DEPTH_TEST);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  m_tonemapProgram.use();
  m_hdrFBO.bindTexture(0, 0);
  m_logFBO.bindTexture(0, 1);
  m_verticalBlurFBO.bindTexture(0, 2);
  m_a.rect.renderMesh();
  checkGL("After tonemap pass");
}

void DeferredRenderer::textPass(const FrameContext &f) {
  m_a.textRenderer.renderText("Cepengine", 20.0f, f.height - 60.0f, 0.6f,
                              glm::vec3{1.0f, 0.8f, 0.2f}, f.width, f.height);
}

#include "geometry_scene.hpp"
#include "check.hpp"

GeometryScene::GeometryScene(Assets &a, int width, int height,
                             GeometryEffect effect)
    : m_a{a}, m_effect{effect} {
  const float w2{width / 2.0f};
  const float h2{height / 2.0f};
  const glm::mat4 viewport{
      glm::vec4(w2, 0.0f, 0.0f, 0.0f), glm::vec4(0.0f, h2, 0.0f, 0.0f),
      glm::vec4(0.0f, 0.0f, 1.0f, 0.0f), glm::vec4(w2, h2, 0.0f, 1.0f)};

  m_wireframe.use();
  m_wireframe.setUniform("ViewportMatrix", viewport);
  m_wireframe.setUniform("Line.Width", 0.75f);
  m_wireframe.setUniform("Line.Color", dark);
  m_wireframe.setLightConstants();

  m_silhouette.use();
  m_silhouette.setLightConstants();
  m_silhouette.setUniform("EdgeWidth", 0.015f);
  m_silhouette.setUniform("PctExtend", 0.25f);
  m_silhouette.setUniform("LineColor", dark);

  m_pointSprite.use();
  m_pointSprite.setUniform("BaseTex", 0);
  m_pointSprite.setUniform("Size2", 0.15f);

  m_bezCurve.use();
  m_bezCurve.setUniform("NumSegments", 50);
  m_bezCurve.setUniform("NumStrips", 1);
  m_bezCurve.setUniform("LineColor", glm::vec4(1.0f, 1.0f, 0.5f, 1.0f));

  m_quadTess.use();
  m_quadTess.setUniform("Inner", 4);
  m_quadTess.setUniform("Outer", 4);
  m_quadTess.setUniform("LineWidth", 1.5f);
  m_quadTess.setUniform("LineColor", dark);
  m_quadTess.setUniform("QuadColor", glm::vec4(1.0f));
  m_quadTess.setUniform("ViewportMatrix", viewport);

  m_surfaceTess.use();
  m_surfaceTess.setUniform("ViewportMatrix", viewport);
  m_surfaceTess.setUniform("TessLevel", 4);
  m_surfaceTess.setUniform("Line.Width", 0.75f);
  m_surfaceTess.setUniform("Line.Color", dark);
  m_surfaceTess.setLightConstants();

  m_depthTess.use();
  m_depthTess.setUniform("ViewportMatrix", viewport);
  m_depthTess.setUniform("MinTessLevel", 2);
  m_depthTess.setUniform("MaxTessLevel", 15);
  m_depthTess.setUniform("MaxDepth", 20.0f);
  m_depthTess.setUniform("MinDepth", 2.0f);
  m_depthTess.setUniform("Line.Width", 0.75f);
  m_depthTess.setUniform("Line.Color", dark);
  m_depthTess.setLightConstants();

  m_teapotMat.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  m_teapotMat.set("Material.Shininess", 128.0f);
  m_teapotMat.set("Material.Alpha", 1.0f);
  m_teapotMat.set("BaseTex", m_a.whiteTex);
  m_teapotMat.set("NormalMap", m_a.gnormalTex);
  m_teapotMat.set("HeightMap", m_a.whiteTex);

  m_pointMat.set("BaseTex", m_a.whiteTex);

  m_ogreMat.set("Material.K", glm::vec3{0.2f});
  m_ogreMat.set("Material.Shininess", 80.0f);
  m_ogreMat.set("Material.Alpha", 0.4f);
  m_ogreMat.set("BaseTex", m_a.ogre_t);
  m_ogreMat.set("NormalMap", m_a.ogre_n);
  m_ogreMat.set("HeightMap", m_a.ogre_h);
}

void GeometryScene::render(const FrameContext &f) {
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  glDisable(GL_CULL_FACE);
  glClearColor(0.25f, 0.25f, 0.3f, 1.0f); // so dark lines and white show up
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

  const glm::mat4 model{
      glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 2.0f, -4.0f})};
  // The teapot patch data is z-up, so stand it upright
  const glm::mat4 patchModel{
      glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 1.0f, -4.0f}) *
      glm::rotate(glm::mat4{1.0f}, glm::radians(-90.0f),
                  glm::vec3{1.0f, 0.0f, 0.0f}) *
      glm::scale(glm::mat4{1.0f}, glm::vec3{0.6f})};

  switch (m_effect) {
  case GeometryEffect::Wireframe:
    m_wireframe.use();
    m_wireframe.setCameraUniforms(f.cc.proj, f.cc.view);
    m_wireframe.setObjectUniforms(f.cc.proj, f.cc.view, model);
    m_wireframe.setLightUniforms(f.cc.view);
    m_teapotMat.bind(m_wireframe);
    m_a.teapot.renderModel(m_wireframe);
    checkGL("After wireframe render");
    break;

  case GeometryEffect::Silhouette:
    m_silhouette.use();
    m_silhouette.setCameraUniforms(f.cc.proj, f.cc.view);
    m_silhouette.setObjectUniforms(f.cc.proj, f.cc.view, model);
    m_silhouette.setLightUniforms(f.cc.view);
    m_ogreMat.bind(m_silhouette);
    m_a.ogre.renderModel(m_silhouette);
    checkGL("After silhouette render");
    break;

  case GeometryEffect::PointSprite:
    m_pointSprite.use();
    m_pointSprite.setCameraUniforms(f.cc.proj, f.cc.view);
    m_pointSprite.setObjectUniforms(f.cc.proj, f.cc.view, model);
    m_pointMat.bind(m_pointSprite);
    m_a.point.renderMesh();
    checkGL("After point sprite render");
    break;

  case GeometryEffect::BezierCurve:
    m_bezCurve.use();
    m_bezCurve.setCameraUniforms(f.cc.proj, f.cc.view);
    m_bezCurve.setObjectUniforms(f.cc.proj, f.cc.view, model);
    m_a.curve.renderMesh();
    checkGL("After Bezier curve render");
    break;

  case GeometryEffect::QuadTess:
    m_quadTess.use();
    m_quadTess.setCameraUniforms(f.cc.proj, f.cc.view);
    m_quadTess.setObjectUniforms(f.cc.proj, f.cc.view, model);
    m_a.quadPatch.renderMesh();
    checkGL("After quad tessellation render");
    break;

  case GeometryEffect::SurfaceTess:
    m_surfaceTess.use();
    m_surfaceTess.setCameraUniforms(f.cc.proj, f.cc.view);
    m_surfaceTess.setObjectUniforms(f.cc.proj, f.cc.view, patchModel);
    m_surfaceTess.setLightUniforms(f.cc.view);
    m_teapotMat.bind(m_surfaceTess);
    m_a.teapotPatches.renderMesh();
    checkGL("After surface tessellation render");
    break;

  case GeometryEffect::DepthTess:
    m_depthTess.use();
    m_depthTess.setCameraUniforms(f.cc.proj, f.cc.view);
    m_depthTess.setObjectUniforms(f.cc.proj, f.cc.view, patchModel);
    m_depthTess.setLightUniforms(f.cc.view);
    m_teapotMat.bind(m_depthTess);
    m_a.teapotPatches.renderMesh();
    checkGL("After depth tessellation render");
    break;
  }
}

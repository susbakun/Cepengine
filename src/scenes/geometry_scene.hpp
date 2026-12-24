#pragma once

#include "assets.hpp"
#include "frame_context.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "scene.hpp"

namespace {
constexpr glm::vec4 dark{0.05f, 0.0f, 0.05f, 1.0f};
} // namespace

enum class GeometryEffect {
  Wireframe,
  Silhouette,
  PointSprite,
  BezierCurve,
  QuadTess,
  SurfaceTess,
  DepthTess
};

class GeometryScene : public Scene {
public:
  GeometryScene(Assets &a, int width, int height, GeometryEffect effect);
  void render(const FrameContext &) override;

private:
  static void prepare(GLSLProgram &p, const FrameContext &f,
                      const glm::mat4 &model);

  Assets &m_a;
  Material m_teapotMat;
  Material m_pointMat;
  Material m_ogreMat;
  GeometryEffect m_effect;

  GLSLProgram m_wireframe{{"shaders/wireframe.vert.glsl",
                           "shaders/wireframe.geom.glsl",
                           "shaders/wireframe.frag.glsl"}};
  GLSLProgram m_silhouette{{"shaders/silhouette.vert.glsl",
                            "shaders/silhouette.geom.glsl",
                            "shaders/silhouette.frag.glsl"}};
  GLSLProgram m_pointSprite{{"shaders/pointsprite.vert.glsl",
                             "shaders/pointsprite.geom.glsl",
                             "shaders/pointsprite.frag.glsl"}};
  GLSLProgram m_bezCurve{{"shaders/flat.vert.glsl", "shaders/bezcurve.tcs.glsl",
                          "shaders/bezcurve.tes.glsl",
                          "shaders/bezcurve.frag.glsl"}};
  GLSLProgram m_quadTess{{"shaders/flat.vert.glsl", "shaders/quadtess.tcs.glsl",
                          "shaders/quadtess.tes.glsl",
                          "shaders/quadtess.geom.glsl",
                          "shaders/quadtess.frag.glsl"}};
  GLSLProgram m_surfaceTess{
      {"shaders/surface.vert.glsl", "shaders/surfacetess.tcs.glsl",
       "shaders/surfacetess.tes.glsl", "shaders/surfacetess.geom.glsl",
       "shaders/surfacetess.frag.glsl"}};
  GLSLProgram m_depthTess{
      {"shaders/surface.vert.glsl", "shaders/surfacedepthtess.tcs.glsl",
       "shaders/surfacetess.tes.glsl", "shaders/surfacetess.geom.glsl",
       "shaders/surfacetess.frag.glsl"}};
};

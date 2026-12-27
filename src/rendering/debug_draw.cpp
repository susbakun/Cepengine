#include "debug_draw.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"
#include "capsule.hpp"
#include "collider.hpp"
#include "glslprogram.hpp"
#include "physics_engine.hpp"
#include <cstddef>
#include <optional>

namespace {
using Lines = std::vector<glm::vec3>;

void addSphere(Lines &out, const glm::vec3 &c, float r) {
  constexpr int n{24};
  for (int i{}; i < n; i++) {
    for (int k{}; k < 2; k++) { // both ends of one segment
      const float t{glm::two_pi<float>() * (i + k) / n};
      const float a{r * std::cos(t)}, b{r * std::sin(t)};
      out.push_back(c + glm::vec3{a, b, 0});
    }
    for (int k{}; k < 2; k++) {
      const float t{glm::two_pi<float>() * (i + k) / n};
      out.push_back(c + glm::vec3{r * std::cos(t), 0, r * std::sin(t)});
    }
    for (int k{}; k < 2; k++) {
      const float t{glm::two_pi<float>() * (i + k) / n};
      out.push_back(c + glm::vec3{0, r * std::cos(t), r * std::sin(t)});
    }
  }
}

void addHemisphere(Lines &out, const glm::vec3 &c, float r, bool isTop = true) {
  constexpr int n{24};
  const float sign{isTop ? 1.0f : -1.0f};

  // XZ plane
  for (int i{}; i < n; i++) {
    for (int k{}; k < 2; k++) {
      const float t{glm::two_pi<float>() * (i + k) / n};

      const float a{r * std::cos(t)};
      const float b{r * std::sin(t)};

      out.push_back(c + glm::vec3{a, 0, b});
    }
  }

  // XY plane
  for (int i{}; i < n / 2; i++) {
    for (int k{}; k < 2; k++) {
      const float t{glm::two_pi<float>() * (i + k) / n};
      const float a{r * std::cos(t)};
      const float b{sign * r * std::sin(t)};

      out.push_back(c + glm::vec3{a, b, 0.0f});
    }

    // ZY plane
    for (int k{}; k < 2; k++) {
      const float t{glm::two_pi<float>() * (i + k) / n};
      const float a{r * std::cos(t)};
      const float b{sign * r * std::sin(t)};

      out.push_back(c + glm::vec3{0.0f, b, a});
    }
  }
}

void addBox(Lines &out, const glm::vec3 &lo, const glm::vec3 &hi) {
  auto corner{[&](int i) {
    return glm::vec3{i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y,
                     i & 4 ? hi.z : lo.z};
  }};
  for (int i{}; i < 8; i++)
    for (int bit : {1, 2, 4})
      if (!(i & bit)) {
        out.push_back(corner(i));
        out.push_back(corner(i | bit)); //
      }
}

void addCapsule(Lines &out, const Capsule &c) {
  const glm::vec3 up{0, c.getHalfHeight(), 0};
  const glm::vec3 top{c.getCenter() + up}, bottom{c.getCenter() - up};
  const float r{c.getRadius()};
  addHemisphere(out, top, r);
  addHemisphere(out, bottom, r);
  for (const glm::vec3 &side : {glm::vec3{r, 0, 0}, glm::vec3{-r, 0, 0},
                                glm::vec3{0, 0, r}, glm::vec3{0, 0, -r}}) {
    out.push_back(top + side);
    out.push_back(bottom + side);
  }
}

void addCollider(Lines &lines, const Collider *collider) {
  if (collider->getType() == Collider::TYPE_SPHERE) {
    const auto *s{static_cast<const BoundingSphere *>(collider)};
    addSphere(lines, s->getCenter(), s->getRadius());
  } else if (collider->getType() == Collider::TYPE_BOX) {
    const auto *b{static_cast<const AABB *>(collider)};
    addBox(lines, b->getMinExtents(), b->getMaxExtents());
  } else if (collider->getType() == Collider::TYPE_CAPSULE) {
    addCapsule(lines, *static_cast<const Capsule *>(collider));
  }
}
} // namespace

DebugDraw::DebugDraw() {
  glGenVertexArrays(1, &m_vao);
  glGenBuffers(1, &m_vbo);
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
  glEnableVertexAttribArray(0);
  glBindVertexArray(0);
}

void DebugDraw::draw(const PhysicsEngine &physics, const glm::mat4 &viewProj,
                     std::optional<std::size_t> picekd) {
  const GLboolean depth{glIsEnabled(GL_DEPTH_TEST)};
  glDisable(GL_DEPTH_TEST);

  m_program.use();
  m_program.setUniform("ViewProj", viewProj);
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

  for (std::size_t i{}; i < physics.getNumObjects(); i++) {
    Lines curr;
    const Collider *collider{physics.getObject(i)->getCollider()};
    if (i == picekd) {
      m_program.setUniform("Color", glm::vec3{0.0f, 1.0f, 0.0f});
    } else {
      m_program.setUniform("Color", glm::vec3{1.0f, 1.0f, 1.0f});
    }
    addCollider(curr, collider);
    glBufferData(GL_ARRAY_BUFFER, curr.size() * sizeof(glm::vec3), curr.data(),
                 GL_STREAM_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(curr.size()));
  }

  glBindVertexArray(0);

  if (depth) {
    glEnable(GL_DEPTH_TEST);
  }
}

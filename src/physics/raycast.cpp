#include "raycast.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"
#include "capsule.hpp"
#include "collider.hpp"
#include <algorithm>
#include <cmath>

namespace {
std::optional<float> raySphere(const Ray &ray, const glm::vec3 &center,
                               float radius) {
  const glm::vec3 centerToOrigin{ray.origin - center};
  const float b{glm::dot(ray.dir, centerToOrigin)};
  const float b2{b * b};
  const float c{glm::dot(centerToOrigin, centerToOrigin) - (radius * radius)};

  if (b2 - c < 0.0f)
    return std::nullopt;

  const float t{-b - std::sqrt(b2 - c)};

  if (t < 0.0f)
    return std::nullopt;

  return t;
}

std::optional<float> rayBox(const Ray &ray, const glm::vec3 &lo,
                            const glm::vec3 &hi) {
  const glm::vec3 t0{(lo - ray.origin) / ray.dir};
  const glm::vec3 t1{(hi - ray.origin) / ray.dir};

  const glm::vec3 a{glm::min(t0, t1)};
  const glm::vec3 b{glm::max(t0, t1)};

  const float enter{std::max({a.x, a.y, a.z})};
  const float exit{std::min({b.x, b.y, b.z})};

  if (enter > exit || enter < 0.0)
    return std::nullopt;

  return enter;
}

std::optional<float> rayCapsule(const Ray &ray, const Capsule *capsule) {
  const glm::vec3 center{capsule->getCenter()};
  const float half{capsule->getHalfHeight()};
  const float radius{capsule->getRadius()};

  const glm::vec3 a{center - glm::vec3{0.0f, half, 0.0f}};
  const glm::vec3 b{center + glm::vec3{0.0f, half, 0.0f}};

  float closest{std::numeric_limits<float>::infinity()};

  // Cylinder intersection
  const glm::vec3 oc{ray.origin - center};

  const float A{ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z};
  const float B{oc.x * ray.dir.x + oc.z * ray.dir.z};
  const float C{oc.x * oc.x + oc.z * oc.z - radius * radius};

  const float discriminant{B * B - A * C};

  if (A > 1e-6f && discriminant >= 0.0f) {
    const float sqrtD{std::sqrt(discriminant)};

    const float t1{(-B - sqrtD) / A};
    const float t2{(-B + sqrtD) / A};

    for (float t : {t1, t2}) {
      if (t < 0.0f || t >= closest)
        continue;

      const glm::vec3 p{ray.origin + ray.dir * t};

      if (p.y >= a.y && p.y <= b.y)
        closest = t;
    }
  }

  // Bottom hemisphere
  if (auto t = raySphere(ray, a, radius)) {
    const glm::vec3 p{ray.origin + ray.dir * *t};

    if (t < closest && p.y <= a.y) {
      closest = *t;
    }
  }

  // Top hemisphere
  if (auto t = raySphere(ray, b, radius)) {
    const glm::vec3 p{ray.origin + ray.dir * *t};

    if (t < closest && p.y >= b.y) {
      closest = *t;
    }
  }

  if (!std::isfinite(closest)) {
    return std::nullopt;
  }

  return closest;
}
} // namespace

std::optional<float> rayCollider(const Ray &ray, const Collider &col) {
  switch (col.getType()) {
  case Collider::TYPE_SPHERE: {
    const BoundingSphere *s{static_cast<const BoundingSphere *>(&col)};
    return raySphere(ray, s->getCenter(), s->getRadius());
  }
  case Collider::TYPE_BOX: {
    const AABB *b{static_cast<const AABB *>(&col)};
    return rayBox(ray, b->getMinExtents(), b->getMaxExtents());
  }
  case Collider::TYPE_CAPSULE: {
    const Capsule *c{static_cast<const Capsule *>(&col)};
    return rayCapsule(ray, c);
  }
  }
  return std::nullopt;
}

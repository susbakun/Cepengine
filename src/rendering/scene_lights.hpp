#pragma once

#include <array>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace SceneLights {
struct LightProperties {
  glm::vec3 La; // ambient
  glm::vec3 Ld; // diffuse
  glm::vec3 Ls; // specular
  glm::vec3 atten;
};

struct PointLight {
  const glm::vec3 pos;
  const LightProperties properties;
};
struct SpotLight {
  const glm::vec3 pos;
  const glm::vec3 target;
  const LightProperties properties;
  const float exponent;
  const float cutoff; // radians
};

constexpr inline PointLight pLight{
    .pos{-5.0f, 7.0f, -4.0f},
    .properties{
        .La{0.1f, 0.1f, 0.1f},
        .Ld{0.8f, 0.8f, 0.8f},
        .Ls{1.5f, 1.5f, 1.5f},
        .atten{1.0f, 0.0f, 0.0156f},
    },
};

constexpr inline SpotLight spLight{
    .pos{-5.0f, 3.0f, 3.0f},
    .target{1.5f, 0.0f, -4.0f},
    .properties{
        .La{0.5f, 0.5f, 0.5f},
        .Ld{3.0f, 1.2f, 0.2f},
        .Ls{5.0f, 2.0f, 0.5f},
        .atten{1.0f, 0.0f, 0.0156f},
    },
    .exponent = 50.0f,
    .cutoff = 0.2617994f, // 15 degrees in radians
};

inline const glm::mat4 &spotViewProj() {
  static const glm::mat4 vp{
      glm::perspective(glm::radians(35.0f), 1.0f, 1.0f, 30.0f) *
      glm::lookAt(spLight.pos, spLight.target, glm::vec3{0, 1, 0})};
  return vp;
}

inline constexpr float pointNear{0.5f};
inline constexpr float pointFar{40.0f};

inline const std::array<glm::mat4, 6> &pointFaceViewProj() {
  static const std::array<glm::mat4, 6> vps{[] {
    const glm::vec3 p{pLight.pos};
    const glm::mat4 proj{
        glm::perspective(glm::radians(90.0f), 1.0f, pointNear, pointFar)};

    // Standard cube-map face directions and up vectors
    struct Face {
      glm::vec3 dir, up;
    };
    const Face faces[6]{
        {{1, 0, 0}, {0, -1, 0}}, {{-1, 0, 0}, {0, -1, 0}}, // +X, -X
        {{0, 1, 0}, {0, 0, 1}},  {{0, -1, 0}, {0, 0, -1}}, // +Y, -Y
        {{0, 0, 1}, {0, -1, 0}}, {{0, 0, -1}, {0, -1, 0}}, // +Z, -Z
    };

    std::array<glm::mat4, 6> out;
    for (int i{}; i < 6; i++)
      out[i] = proj * glm::lookAt(p, p + faces[i].dir, faces[i].up);
    return out;
  }()};
  return vps;
}

} // namespace SceneLights
#pragma once

#include <array>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace SceneLights {
constexpr int kMaxPointLights = 8; // must match MAX_POINT_LIGHTS in GLSL
constexpr int kMaxShadowLights =
    4; // only the first N point lights cast shadows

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
  glm::vec3 pos;
  glm::vec3 target;
  const LightProperties properties;
  const float exponent;
  const float cutoff; // radians
  bool isEnabled;
};

inline constexpr glm::vec3 globalAmbient{0.6f};

inline constexpr std::array<PointLight, 3> pLights{{
    {.pos{-5.0f, 7.0f, 4.0f},
     .properties{.La{0.0f},
                 .Ld{0.8f, 0.8f, 0.8f},
                 .Ls{1.5f, 1.5f, 1.5f},
                 .atten{1.0f, 0.0f, 0.0156f}}},
    {
        .pos{6.0f, 7.0f, -2.0f},
        .properties{.La{0.0f},
                    .Ld{1.0f, 0.5f, 0.2f},
                    .Ls{1.5f, 0.8f, 0.3f},
                    .atten{1.0f, 0.0f, 0.0156f}}, // warm
    },
    {
        .pos{0.0f, 7.0f, -8.0f},
        .properties{.La{0.0f},
                    .Ld{0.2f, 0.4f, 1.0f},
                    .Ls{0.4f, 0.8f, 1.5f},
                    .atten{1.0f, 0.0f, 0.0156f}}, // cool
    },
}};

inline glm::vec3 spotUp{0.0f, 1.0f, 0.0f};
inline SpotLight spLight{
    .pos{0.0f, 1.0f, 2.0f},
    .target{0.0f, 0.0f, -1.0f},
    .properties{
        .La{0.1f, 0.1f, 0.1f},
        .Ld{3.0f, 3.0f, 3.0f},
        .Ls{5.0f, 5.0f, 5.0f},
        .atten{1.0f, 0.0f, 0.0156f},
    },
    .exponent = 50.0f,
    .cutoff = 0.2617994f, // 15 degrees in radians
    .isEnabled = true,
};

inline void updateSpot(const glm::mat4 &view) {
  const glm::mat4 inv{glm::inverse(view)};
  spLight.pos = glm::vec3{inv[3]} - glm::vec3{0.0f, 1.0f, 0.0f};
  spLight.target = spLight.pos - glm::vec3{inv[2]};
  spotUp = glm::vec3{inv[1]};
}

inline const glm::mat4 spotViewProj(const glm::vec3 &up) {
  return glm::perspective(glm::radians(35.0f), 1.0f, 1.0f, 30.0f) *
         glm::lookAt(spLight.pos, spLight.target, up);
}

inline constexpr float pointNear{0.5f};
inline constexpr float pointFar{40.0f};

inline const std::array<glm::mat4, 6> &pointFaceViewProj(int light) {
  static const auto all{[] {
    const glm::mat4 proj{
        glm::perspective(glm::radians(90.0f), 1.0f, pointNear, pointFar)};
    struct Face {
      glm::vec3 dir, up;
    };
    const Face faces[6]{
        {{1, 0, 0}, {0, -1, 0}}, {{-1, 0, 0}, {0, -1, 0}},
        {{0, 1, 0}, {0, 0, 1}},  {{0, -1, 0}, {0, 0, -1}},
        {{0, 0, 1}, {0, -1, 0}}, {{0, 0, -1}, {0, -1, 0}},
    };
    std::array<std::array<glm::mat4, 6>, pLights.size()> out{};
    for (std::size_t l{}; l < pLights.size(); l++)
      for (int i{}; i < 6; i++)
        out[l][i] =
            proj * glm::lookAt(pLights[l].pos, pLights[l].pos + faces[i].dir,
                               faces[i].up);
    return out;
  }()};
  return all[light];
}

} // namespace SceneLights

#pragma once

#include "glslprogram.hpp"
#include "texture.hpp"
#include <array>
#include <freetype2/ft2build.h>
#include <memory>
#include FT_FREETYPE_H
#include <glm/glm.hpp>

struct Character {
  std::unique_ptr<Texture> texture;
  glm::ivec2 size;
  glm::ivec2 bearing;
  unsigned int advance;
};

class TextRenderer {
public:
  explicit TextRenderer(const std::string &fontPath, int pixelHeight);
  ~TextRenderer();
  TextRenderer(const TextRenderer &) = delete;
  TextRenderer &operator=(const TextRenderer &) = delete;

  void renderText(const std::string &text, float x, float y, float scale,
                  const glm::vec3 &color, int screenW, int screenH);

private:
  FT_Library m_ft{};
  FT_Face m_face{};

  GLuint m_vao{0}, m_vbo{0};
  std::array<Character, 128> m_chars{};

  GLSLProgram m_program{{"shaders/text.vert.glsl", "shaders/text.frag.glsl"}};
};
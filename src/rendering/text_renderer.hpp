#pragma once

#include <freetype2/ft2build.h>
#include <map>
#include FT_FREETYPE_H
#include <glm/glm.hpp>

struct Character {
  unsigned int textureID; // ID handle of the glyph texture
  glm::ivec2 size;
  glm::ivec2 bearing;
  unsigned int advance;
};

class TextRenderer {
public:
  explicit TextRenderer();
  ~TextRenderer();
  TextRenderer(const TextRenderer &) = delete;
  TextRenderer &operator=(const TextRenderer &) = delete;

private:
  FT_Library m_ft;
  FT_Face m_face;

  std::map<char, Character> m_characters{};
};
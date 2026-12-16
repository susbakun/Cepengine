#include "text_renderer.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"

#include <glad/gl.h>
#include <iostream>

TextRenderer::TextRenderer() {
  if (FT_Init_FreeType(&m_ft)) {
    std::cerr << "FreeType: Could not init FreeType Library" << "\n";
    return;
  }

  FT_Face face;
  if (FT_New_Face(m_ft, "assets/fonts/Antonio-Regular.ttf", 0, &m_face)) {
    std::cerr << "FreeType: Failed to load font" << "\n";
    return;
  }

  FT_Set_Pixel_Sizes(face, 0, 48);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

  for (unsigned char c{}; c < 128; c++) {
    if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
      std::cerr << "FreeType: Failed to load Glyph" << "\n";
      return;
    }

    Texture texture{static_cast<int>(face->glyph->bitmap.width),
                    static_cast<int>(face->glyph->bitmap.rows),
                    face->glyph->bitmap.buffer, TexturePresets::GlyphTexture};

    Character character{
        texture.getId(),
        glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
        glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
        static_cast<unsigned int>(face->glyph->advance.x)};

    m_characters[c] = character;
  }
}

TextRenderer::~TextRenderer() {
  FT_Done_Face(m_face);
  FT_Done_FreeType(m_ft);
}
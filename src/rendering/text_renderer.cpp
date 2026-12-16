#include "text_renderer.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"

#include <glad/gl.h>
#include <iostream>

TextRenderer::TextRenderer(const std::string &fontPath, int pixelHeight) {
  if (FT_Init_FreeType(&m_ft)) {
    std::cerr << "FreeType: Could not init FreeType Library" << "\n";
    return;
  }

  FT_Face face;
  if (FT_New_Face(m_ft, fontPath.c_str(), 0, &m_face)) {
    std::cerr << "FreeType: Failed to load font" << "\n";
    return;
  }

  FT_Set_Pixel_Sizes(m_face, 0, pixelHeight);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction

  for (unsigned c{}; c < 128; c++) {
    if (FT_Load_Char(m_face, c, FT_LOAD_RENDER)) {
      std::cerr << "FreeType: Failed to load Glyph" << "\n";
      return;
    }

    int width{static_cast<int>(m_face->glyph->bitmap.width)};
    int height{static_cast<int>(m_face->glyph->bitmap.rows)};
    glm::ivec2 size{
        glm::ivec2(m_face->glyph->bitmap.width, m_face->glyph->bitmap.rows)};
    glm::ivec2 bearing{
        glm::ivec2(m_face->glyph->bitmap_left, m_face->glyph->bitmap_top)};
    unsigned int advance{static_cast<unsigned int>(m_face->glyph->advance.x)};

    auto texture{std::make_unique<Texture>(width, height,
                                           m_face->glyph->bitmap.buffer,
                                           TexturePresets::GlyphTexture)};

    m_chars[c] = {std::move(texture), size, bearing, advance};
  }
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glBindTexture(GL_TEXTURE_2D, 0);

  FT_Done_Face(m_face);
  FT_Done_FreeType(m_ft);

  // One reusable quad: 6 vertices x (x, y, u, v), rewritten for every character
  glGenVertexArrays(1, &m_vao);
  glGenBuffers(1, &m_vbo);
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr,
               GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
  glBindVertexArray(0);

  m_program.use();
  m_program.setUniform("Glyph", 0);
}

void TextRenderer::renderText(const std::string &text, float x, float y,
                              float scale, const glm::vec3 &color, int screenW,
                              int screenH) {
  // Remember the state we change, so drawing text can't break the next pass
  const GLboolean depth{glIsEnabled(GL_DEPTH_TEST)};
  const GLboolean cull{glIsEnabled(GL_CULL_FACE)};
  const GLboolean blend{glIsEnabled(GL_BLEND)};

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  m_program.use();
  m_program.setUniform("Projection",
                       glm::ortho(0.0f, static_cast<float>(screenW), 0.0f,
                                  static_cast<float>(screenH)));

  m_program.setUniform("TextColor", color);

  glBindVertexArray(m_vao);
  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

  for (const char c : text) {
    const auto code{static_cast<unsigned int>(c)};
    if (code >= m_chars.size())
      continue;
    const Character &ch{m_chars[code]};

    const float xPos{x + ch.bearing.x * scale};
    const float yPos{y - (ch.size.y - ch.bearing.y) * scale};
    const float w{ch.size.x * scale};
    const float h{ch.size.y * scale};

    const float v[6][4]{
        {xPos, yPos + h, 0.0f, 0.0f},    {xPos, yPos, 0.0f, 1.0f},
        {xPos + w, yPos, 1.0f, 1.0f},

        {xPos, yPos + h, 0.0f, 0.0f},    {xPos + w, yPos, 1.0f, 1.0f},
        {xPos + w, yPos + h, 1.0f, 0.0f}};

    ch.texture->useTexture();

    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(v), v);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    x += (ch.advance >> 6) *
         scale; // FreeType measures the advance in 1/64 pixels
  }

  glBindVertexArray(0);

  if (depth)
    glEnable(GL_DEPTH_TEST);
  if (cull)
    glEnable(GL_CULL_FACE);
  if (!blend)
    glDisable(GL_BLEND);
}

TextRenderer::~TextRenderer() {
  glDeleteBuffers(1, &m_vbo);
  glDeleteVertexArrays(1, &m_vao);
}
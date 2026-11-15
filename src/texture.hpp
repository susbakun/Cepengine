#pragma once

#include <glad/gl.h>
#include <string>

class Texture {
public:
  Texture(const std::string &fileLoc, GLint wrapMode = GL_REPEAT);
  // Used for fbos
  Texture(int width, int height, int noComponents, GLint minFilter = GL_NEAREST,
          GLint maxFilter = GL_NEAREST, bool hdr = false);

  GLuint getId() const;

  void useTexture(GLuint textureUnit = 0) const;
  void clearTexture();

  ~Texture();

private:
  GLuint m_textureId{};

  int m_width{};
  int m_height{};
  int m_noComponents{};
};
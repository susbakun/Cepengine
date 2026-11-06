#pragma once

#include <glad/gl.h>
#include <string>

class Texture {
public:
  Texture(const std::string &fileLoc);

  bool loadTexture(GLint wrapMode = GL_REPEAT);

  void useTexture(GLuint textureUnit = GL_TEXTURE0) const;
  void clearTexture();

  ~Texture();

private:
  GLuint m_textureId{};

  int m_width{};
  int m_height{};
  int m_noComponents{};

  const std::string m_fileLoc{};
};
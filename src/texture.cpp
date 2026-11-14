#include <string>
#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "texture.hpp"
#include <array>
#include <iostream>

Texture::Texture(const std::string &fileLoc, GLint wrapMode) {
  stbi_set_flip_vertically_on_load(1);
  unsigned char *texData =
      stbi_load(fileLoc.data(), &m_width, &m_height, &m_noComponents, 0);

  if (!texData) {
    std::cerr << "failed to find " << fileLoc << "\n";
    return;
  }

  GLenum internalFormat, format;
  if (m_noComponents == 1) {
    internalFormat = GL_RED;
    format = GL_RED;
  } else if (m_noComponents == 3) {
    internalFormat = GL_RGB8;
    format = GL_RGB;
  } else if (m_noComponents == 4) {
    internalFormat = GL_RGBA8;
    format = GL_RGBA;
  }
  glGenTextures(1, &m_textureId);
  glBindTexture(GL_TEXTURE_2D, m_textureId);

  glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, m_width, m_height, 0, format,
               GL_UNSIGNED_BYTE, texData);

  if (wrapMode == GL_CLAMP_TO_BORDER) {
    std::array<float, 4> borderColor{0.0f, 0.0f, 0.0f, 0.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR,
                     borderColor.data());
  }

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glGenerateMipmap(GL_TEXTURE_2D);

  glBindTexture(GL_TEXTURE_2D, 0);

  stbi_image_free(texData);
  return;
}

Texture::Texture(int width, int height, int noComponents)
    : m_width{width}, m_height{height}, m_noComponents{noComponents} {

  GLenum internalFormat, format;
  if (noComponents == 1) {
    internalFormat = GL_RED;
    format = GL_RED;
  } else if (noComponents == 3) {
    internalFormat = GL_RGB8;
    format = GL_RGB;
  } else if (noComponents == 4) {
    internalFormat = GL_RGBA8;
    format = GL_RGBA;
  }

  glGenTextures(1, &m_textureId);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, m_textureId);
  glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format,
               GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

GLuint Texture::getId() const { return m_textureId; }

void Texture::useTexture(GLuint textureUnit) const {
  glActiveTexture(GL_TEXTURE0 + textureUnit);
  glBindTexture(GL_TEXTURE_2D, m_textureId);
}

Texture::~Texture() {
  glDeleteTextures(1, &m_textureId);
  m_textureId = 0;
}
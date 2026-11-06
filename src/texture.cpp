#define STB_IMAGE_IMPLEMENTATION

#include "texture.hpp"
#include "stb_image.h"
#include <array>
#include <iostream>

Texture::Texture(const std::string &fileLoc) : m_fileLoc{fileLoc} {}

bool Texture::loadTexture(GLint wrapMode) {
  unsigned char *texData =
      stbi_load(m_fileLoc.data(), &m_width, &m_height, &m_noComponents, 0);

  if (!texData) {
    std::cerr << "failed to find " << m_fileLoc << "\n";
    return false;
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
  return true;
}

void Texture::useTexture(GLuint textureUnit) const {
  glActiveTexture(textureUnit);
  glBindTexture(GL_TEXTURE_2D, m_textureId);
}

Texture::~Texture() {
  glDeleteTextures(1, &m_textureId);
  m_textureId = 0;
}
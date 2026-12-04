#include <string>
#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "texture.hpp"
#include <array>
#include <iostream>

Texture::Texture(const std::string &fileLoc, const TextureDesc &desc) {
  // stbi_set_flip_vertically_on_load(1);

  int noComponents{};
  unsigned char *texData =
      stbi_load(fileLoc.data(), &m_width, &m_height, &noComponents, 0);

  if (!texData) {
    std::cerr << "failed to find " << fileLoc << "\n";
    return;
  }

  GLenum internalFormat{}, format{};

  switch (noComponents) {
  case 1:
    internalFormat = GL_R8;
    format = GL_RED;
    break;

  case 2:
    internalFormat = GL_RG8;
    format = GL_RG;
    break;

  case 3:
    internalFormat = desc.sRGB ? GL_SRGB8 : GL_RGB8;
    format = GL_RGB;
    break;

  case 4:
    internalFormat = desc.sRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    format = GL_RGBA;
    break;

  default:
    stbi_image_free(texData);
    throw std::runtime_error("Unsupported texture format");
  }

  glGenTextures(1, &m_textureId);
  glBindTexture(GL_TEXTURE_2D, m_textureId);

  glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, m_width, m_height, 0, format,
               GL_UNSIGNED_BYTE, texData);

  if ((desc.wrapS == GL_CLAMP_TO_BORDER) || (desc.wrapT == GL_CLAMP_TO_BORDER))
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR,
                     desc.borderColor.data());

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, desc.wrapS);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, desc.wrapT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, desc.minFilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, desc.magFilter);

  if (desc.generateMipmaps)
    glGenerateMipmap(GL_TEXTURE_2D);

  glBindTexture(GL_TEXTURE_2D, 0);

  stbi_image_free(texData);
  return;
}

Texture::Texture(int width, int height, const void *data,
                 const TextureDesc &desc)
    : Texture(width, height, 1, data, desc) {}

Texture::Texture(int width, int height, int depth, const void *data,
                 const TextureDesc &desc)
    : m_width{width}, m_height{height}, m_depth{depth}, m_target{desc.target} {
  GLenum format{GL_RGBA};
  GLenum type{GL_UNSIGNED_BYTE};
  switch (desc.internalFormat) {
  case GL_R32F:
    format = GL_RED;
    type = GL_FLOAT;
    break;
  case GL_R16F:
    format = GL_RED;
    type = GL_FLOAT;
    break;
  case GL_RG32F:
    format = GL_RG;
    type = GL_FLOAT;
    break;
  case GL_RGB32F:
    format = GL_RGB;
    type = GL_FLOAT;
    break;
  case GL_RGB16F:
    format = GL_RGB;
    type = GL_FLOAT;
    break;
  case GL_RGBA32F:
    format = GL_RGBA;
    type = GL_FLOAT;
    break;
  case GL_RGBA16F:
    format = GL_RGBA;
    type = GL_FLOAT;
    break;
  case GL_RGBA8:
    format = GL_RGBA;
    type = GL_UNSIGNED_BYTE;
    break;
  case GL_DEPTH_COMPONENT16:
  case GL_DEPTH_COMPONENT24:
  case GL_DEPTH_COMPONENT32F:
    format = GL_DEPTH_COMPONENT;
    type = GL_FLOAT;
    break;
  default:
    throw std::runtime_error("Texture: unsupported internal format");
  }

  glGenTextures(1, &m_textureId);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(m_target, m_textureId);

  if (m_target == GL_TEXTURE_CUBE_MAP) {
    for (int f{}; f < 6; f++)
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, desc.internalFormat,
                   width, height, 0, format, type, nullptr);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_R, desc.wrapR);
  } else if (m_target == GL_TEXTURE_3D) {
    glTexImage3D(GL_TEXTURE_3D, 0, desc.internalFormat, width, height, depth, 0,
                 format, type, data);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_R, desc.wrapR);
  } else {
    glTexImage2D(GL_TEXTURE_2D, 0, desc.internalFormat, width, height, 0,
                 format, type, data);
  }
  glTexParameteri(m_target, GL_TEXTURE_WRAP_S, desc.wrapS);
  glTexParameteri(m_target, GL_TEXTURE_WRAP_T, desc.wrapT);
  glTexParameteri(m_target, GL_TEXTURE_MIN_FILTER, desc.minFilter);
  glTexParameteri(m_target, GL_TEXTURE_MAG_FILTER, desc.magFilter);

  if (desc.wrapS == GL_CLAMP_TO_BORDER || desc.wrapT == GL_CLAMP_TO_BORDER)
    glTexParameterfv(m_target, GL_TEXTURE_BORDER_COLOR,
                     desc.borderColor.data());

  if (desc.compareMode != GL_NONE) {
    glTexParameteri(m_target, GL_TEXTURE_COMPARE_MODE, desc.compareMode);
    glTexParameteri(m_target, GL_TEXTURE_COMPARE_FUNC, desc.compareFunc);
  }

  if (desc.generateMipmaps)
    glGenerateMipmap(m_target);
}

GLuint Texture::getId() const { return m_textureId; }

void Texture::useTexture(GLuint textureUnit) const {
  glActiveTexture(GL_TEXTURE0 + textureUnit);
  glBindTexture(m_target, m_textureId);
}

Texture::~Texture() {
  glDeleteTextures(1, &m_textureId);
  m_textureId = 0;
}
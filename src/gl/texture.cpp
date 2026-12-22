#include <string>
#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "texture.hpp"
#include <array>
#include <iostream>

namespace {
struct PixelFormat {
  GLenum internal, format;
};

PixelFormat pixelFormat(int components, bool srgb) {
  switch (components) {
  case 1:
    return {GL_R8, GL_RED};
  case 2:
    return {GL_RG8, GL_RG};
  case 3:
    return {static_cast<GLenum>(srgb ? GL_SRGB8 : GL_RGB8), GL_RGB};
  case 4:
    return {static_cast<GLenum>(srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8), GL_RGBA};
  }
  throw std::runtime_error("Unsupported texture format");
}
} // namespace

Texture::Texture(const std::string &fileLoc, const TextureDesc &desc) {
  int noComponents{};
  unsigned char *texData =
      stbi_load(fileLoc.data(), &m_width, &m_height, &noComponents, 0);

  if (!texData) {
    std::cerr << "failed to find " << fileLoc << "\n";
    return;
  }

  PixelFormat pf{pixelFormat(noComponents, desc.sRGB)};

  glGenTextures(1, &m_textureId);
  glBindTexture(GL_TEXTURE_2D, m_textureId);

  glTexImage2D(GL_TEXTURE_2D, 0, pf.internal, m_width, m_height, 0, pf.format,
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

Texture::Texture(const std::array<std::string, 6> &faces,
                 const TextureDesc &desc)
    : m_target{GL_TEXTURE_CUBE_MAP} {

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  glGenTextures(1, &m_textureId);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_CUBE_MAP, m_textureId);

  for (std::size_t i{}; i < 6; i++) {
    int w{}, h{}, components{};
    unsigned char *pixels{stbi_load(faces[i].c_str(), &w, &h, &components, 0)};

    if (!pixels) {
      std::cerr << "failed to find " << faces[i] << "\n";
      glDeleteTextures(1, &m_textureId);
      m_textureId = 0;
      return;
    }

    const auto [internal, format]{pixelFormat(components, desc.sRGB)};
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i), 0,
                 internal, w, h, 0, format, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);

    m_width = w;
    m_height = h;
  }

  glTexParameteri(m_target, GL_TEXTURE_WRAP_S, desc.wrapS);
  glTexParameteri(m_target, GL_TEXTURE_WRAP_T, desc.wrapT);
  glTexParameteri(m_target, GL_TEXTURE_WRAP_R, desc.wrapR);
  glTexParameteri(m_target, GL_TEXTURE_MIN_FILTER, desc.minFilter);
  glTexParameteri(m_target, GL_TEXTURE_MAG_FILTER, desc.magFilter);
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
  case GL_R8:
    format = GL_RED;
    type = GL_UNSIGNED_BYTE;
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
  } else if (m_target == GL_TEXTURE_CUBE_MAP_ARRAY) {
    glTexImage3D(GL_TEXTURE_CUBE_MAP_ARRAY, 0, desc.internalFormat, width,
                 height, depth, 0, format, type, nullptr);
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
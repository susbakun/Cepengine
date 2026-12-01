#pragma once

#include <array>
#include <glad/gl.h>
#include <string>

struct TextureDesc {
  GLenum internalFormat{GL_RGBA16F};

  GLenum minFilter{GL_LINEAR};
  GLenum magFilter{GL_LINEAR};

  GLenum wrapS{GL_CLAMP_TO_EDGE};
  GLenum wrapT{GL_CLAMP_TO_EDGE};

  bool generateMipmaps{true};
  bool sRGB{false};

  std::array<float, 4> borderColor{0.0f, 0.0f, 0.0f, 0.0f};
  GLenum compareMode{GL_NONE}; // GL_COMPARE_REF_TO_TEXTURE for shadow maps
  GLenum compareFunc{GL_LESS};
};

class Texture {
public:
  Texture(const std::string &fileLoc, const TextureDesc &desc = {});
  // Used for fbos
  Texture(int width, int height, const void *data = nullptr,
          const TextureDesc &desc = {});

  GLuint getId() const;

  void useTexture(GLuint textureUnit = 0) const;
  void clearTexture();

  ~Texture();

private:
  GLuint m_textureId{};

  int m_width{};
  int m_height{};
};
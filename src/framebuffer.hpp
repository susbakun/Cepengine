#pragma once

#include "texture.hpp"
#include <glad/gl.h>
#include <memory>

class Framebuffer {
public:
  Framebuffer(GLint width, GLint height, int noTextureChannels = 4,
              GLint minFilter = GL_NEAREST, GLint maxFilter = GL_NEAREST,
              bool hdrTexture = false);

  Texture &getRenderTex() const;

  GLint getWidth() const;
  GLint getHeight() const;

  void bindTexture(GLuint textureUnit = 0);

  void use() const;

private:
  GLuint m_fbo{};
  std::unique_ptr<Texture> m_renderTex{nullptr};
  GLuint m_depthBuf{};

  GLint m_width{};
  GLint m_height{};
};
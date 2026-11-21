#pragma once

#include "texture.hpp"

#include <glad/gl.h>
#include <vector>

class Framebuffer {
public:
  Framebuffer(GLint width, GLint height,
              const std::vector<TextureDesc> &attachments);

  GLint getWidth() const;
  GLint getHeight() const;

  void bindTexture(GLuint attachment, GLuint textureUnit = 0) const;

  void use() const;

  void blitDepthTo(const Framebuffer &dst) const;

private:
  GLuint m_fbo{};
  std::vector<Texture> m_colorAttachments{};
  GLuint m_depthBuf{};
  GLint m_width{};
  GLint m_height{};
};
#pragma once

#include "framebuffer.hpp"
#include "glad/gl.h"

class GBuffer {
public:
  GBuffer(int width, int height);

  void use() const;

  void bindPosition(GLuint textureUnit) const;
  void bindNormal(GLuint textureUnit) const;
  void bindAlbedo(GLuint textureUnit) const;
  void bindSpecular(GLuint textureUnit) const;

  void blitDepthTo(const Framebuffer &dst) const;

private:
  enum Attachment { Position = 0, Normal, Albedo, Specular };

  Framebuffer m_framebuffer;
};
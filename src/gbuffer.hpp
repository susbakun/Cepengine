#pragma once

#include "framebuffer.hpp"
#include "glad/gl.h"

class GBuffer {
public:
  GBuffer(int width, int height);

  void bind() const;

  void bindPosition(GLuint textureUnit) const;
  void bindNormal(GLuint textureUnit) const;
  void bindAlbedo(GLuint textureUnit) const;

private:
  enum Attachment { Position = 0, Normal, Albedo };

  Framebuffer m_framebuffer;
};
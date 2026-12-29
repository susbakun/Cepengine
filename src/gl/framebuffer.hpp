#pragma once

#include "texture.hpp"

#include <glad/gl.h>
#include <memory>
#include <vector>

enum class DepthKind {
  None,
  Renderbuffer,
  Texture,
  CubeTexture,
  CubeArrayTexture
};

class Framebuffer {
public:
  Framebuffer(GLint width, GLint height,
              const std::vector<TextureDesc> &attachments,
              DepthKind depthKind = DepthKind::Renderbuffer,
              int depthLayers = 1);

  GLint getWidth() const;
  GLint getHeight() const;

  void bindTexture(GLuint attachment, GLuint textureUnit = 0) const;
  void bindDepthTexture(GLuint textureUnit) const;
  void selectDepthFace(int face) const;
  void selectDepthLayer(int layer) const;
  void generateMipmaps(GLuint attachment) const;

  void use() const;

  void blitColorTo(const Framebuffer &dst) const;
  void blitDepthTo(const Framebuffer &dst) const;
  void blitToScreen(int x, int y, int w, int h);

  ~Framebuffer();

private:
  GLuint m_fbo{};
  std::vector<Texture> m_colorAttachments{};
  std::unique_ptr<Texture> m_depthTex; // only for Kind::Texture
  GLuint m_depthBuf{};
  GLint m_width{};
  GLint m_height{};
};

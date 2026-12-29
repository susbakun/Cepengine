#include "framebuffer.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"
#include <cstddef>
#include <iostream>
#include <print>
#include <vector>

Framebuffer::Framebuffer(GLint width, GLint height,
                         const std::vector<TextureDesc> &attachments,
                         DepthKind depthKind, int depthLayers)
    : m_width{width}, m_height{height} {
  // Generate and bind the framebuffer
  glGenFramebuffers(1, &m_fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

  m_colorAttachments.reserve(attachments.size());
  for (std::size_t i{}; i < attachments.size(); i++) {
    // Create the texture object
    m_colorAttachments.emplace_back(width, height, nullptr, attachments[i]);

    // Bind the texture to the FBO
    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i),
                           GL_TEXTURE_2D, m_colorAttachments.back().getId(), 0);
  }

  // Set the targets for the fragment output variable
  std::vector<GLenum> drawBuffers{};
  for (std::size_t i{}; i < attachments.size(); i++) {
    drawBuffers.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i));
  }

  if (attachments.empty()) {
    glDrawBuffer(GL_NONE); // depth-only FBO
    glReadBuffer(GL_NONE);
  } else {
    glDrawBuffers(static_cast<GLsizei>(drawBuffers.size()), drawBuffers.data());
  }

  switch (depthKind) {
  case DepthKind::Renderbuffer:
    // Create the depth buffer
    glGenRenderbuffers(1, &m_depthBuf);
    glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuf);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);
    // Bind the depth buffer to the FBO
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, m_depthBuf);
    break;
  // Used only for shadowmaps
  case DepthKind::Texture: // 2D, for the spot light
    m_depthTex = std::make_unique<Texture>(width, height, nullptr,
                                           TexturePresets::ShadowMap);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                           m_depthTex->getId(), 0);
    break;
  case DepthKind::CubeTexture: // for the point light
    m_depthTex = std::make_unique<Texture>(width, height, nullptr,
                                           TexturePresets::ShadowCube);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_CUBE_MAP_POSITIVE_X, m_depthTex->getId(),
                           0);
    break;
  case DepthKind::CubeArrayTexture:
    m_depthTex = std::make_unique<Texture>(width, height, depthLayers, nullptr,
                                           TexturePresets::ShadowCubeArray);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              m_depthTex->getId(), 0, 0);
    break;
  case DepthKind::None:
    break;
  }

  GLenum result{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
  if (result == GL_FRAMEBUFFER_COMPLETE) {
    std::println("Framebuffer is complete");
  } else {
    std::cerr << "Framebuffer error: " << result << "\n";
  }

  // Unbind the framebuffer and revert to default framebuffer
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

GLint Framebuffer::getWidth() const { return m_width; }
GLint Framebuffer::getHeight() const { return m_height; }

void Framebuffer::bindTexture(GLuint attachment, GLuint textureUnit) const {
  m_colorAttachments[attachment].useTexture(textureUnit);
}

void Framebuffer::bindDepthTexture(GLuint textureUnit) const {
  m_depthTex->useTexture(textureUnit);
}

void Framebuffer::selectDepthFace(int face) const {
  glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                         GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                         m_depthTex->getId(), 0);
}

void Framebuffer::selectDepthLayer(int layer) const {
  glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
  glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            m_depthTex->getId(), 0, layer);
}

void Framebuffer::generateMipmaps(GLuint attachment) const {
  glBindTexture(GL_TEXTURE_2D, m_colorAttachments[attachment].getId());
  glGenerateMipmap(GL_TEXTURE_2D);
}

void Framebuffer::use() const {
  glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
  glViewport(0, 0, m_width, m_height);
}

void Framebuffer::blitColorTo(const Framebuffer &dst) const {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst.m_fbo);
  glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, dst.m_width, dst.m_height,
                    GL_COLOR_BUFFER_BIT, GL_LINEAR);
}

void Framebuffer::blitDepthTo(const Framebuffer &dst) const {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst.m_fbo);
  glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, dst.m_width, dst.m_height,
                    GL_DEPTH_BUFFER_BIT, GL_NEAREST);
}

void Framebuffer::blitToScreen(int x, int y, int w, int h) {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
  glBlitFramebuffer(0, 0, m_width, m_height, x, y, w + x, h + y,
                    GL_COLOR_BUFFER_BIT, GL_LINEAR);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

Framebuffer::~Framebuffer() { glDeleteFramebuffers(1, &m_fbo); }

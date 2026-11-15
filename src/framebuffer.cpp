#include "framebuffer.hpp"
#include "texture.hpp"
#include <iostream>
#include <print>

Framebuffer::Framebuffer(GLint width, GLint height, int noTextureChannels,
                         GLint minFilter, GLint maxFilter, bool hdrTexture)
    : m_width{width}, m_height{height} {
  // Generate and bind the framebuffer
  glGenFramebuffers(1, &m_fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

  // Create the texture object
  m_renderTex = std::make_unique<Texture>(width, height, noTextureChannels,
                                          minFilter, maxFilter, hdrTexture);

  // Bind the texture to the FBO
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         m_renderTex->getId(), 0);

  // Create the depth buffer
  glGenRenderbuffers(1, &m_depthBuf);
  glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuf);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);

  // Bind the depth buffer to the FBO
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            GL_RENDERBUFFER, m_depthBuf);

  // Set the targets for the fragment output variable
  GLenum drawBuffers[]{GL_COLOR_ATTACHMENT0};
  glDrawBuffers(1, drawBuffers);

  GLenum result{glCheckFramebufferStatus(GL_FRAMEBUFFER)};
  if (result == GL_FRAMEBUFFER_COMPLETE) {
    std::println("Framebuffer is complete");
  } else {
    std::cerr << "Framebuffer error: " << result << "\n";
  }

  // Unbind the framebuffer and revert to default framebuffer
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

Texture &Framebuffer::getRenderTex() const { return *m_renderTex; }

GLint Framebuffer::getWidth() const { return m_width; }
GLint Framebuffer::getHeight() const { return m_height; }

void Framebuffer::bindTexture(GLuint textureUnit) {
  m_renderTex->useTexture(textureUnit);
}

void Framebuffer::use() const { glBindFramebuffer(GL_FRAMEBUFFER, m_fbo); }
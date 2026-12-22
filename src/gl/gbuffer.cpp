#include "gbuffer.hpp"

namespace {

const std::vector<TextureDesc> GBufferAttachments{
    // Position
    {
        .internalFormat = GL_RGB16F,
        .minFilter = GL_NEAREST,
        .magFilter = GL_NEAREST,
        .wrapS = GL_CLAMP_TO_EDGE,
        .wrapT = GL_CLAMP_TO_EDGE,
        .generateMipmaps = false,
    },
    // Normals
    {
        .internalFormat = GL_RGB16F,
        .minFilter = GL_NEAREST,
        .magFilter = GL_NEAREST,
        .wrapS = GL_CLAMP_TO_EDGE,
        .wrapT = GL_CLAMP_TO_EDGE,
        .generateMipmaps = false,
    },
    // Albedo
    {
        .internalFormat = GL_RGBA16F,
        .minFilter = GL_NEAREST,
        .magFilter = GL_NEAREST,
        .wrapS = GL_CLAMP_TO_EDGE,
        .wrapT = GL_CLAMP_TO_EDGE,
        .generateMipmaps = false,
        .sRGB = false,
    },
    // Specular strength
    {
        .internalFormat = GL_R8,
        .minFilter = GL_NEAREST,
        .magFilter = GL_NEAREST,
        .generateMipmaps = false,
    }};
}

GBuffer::GBuffer(int width, int height)
    : m_framebuffer{width, height, GBufferAttachments} {}

void GBuffer::use() const { m_framebuffer.use(); }

void GBuffer::bindPosition(GLuint textureUnit) const {
  m_framebuffer.bindTexture(Position, textureUnit);
}

void GBuffer::bindNormal(GLuint textureUnit) const {
  m_framebuffer.bindTexture(Normal, textureUnit);
}

void GBuffer::bindAlbedo(GLuint textureUnit) const {
  m_framebuffer.bindTexture(Albedo, textureUnit);
}

void GBuffer::bindSpecular(GLuint textureUnit) const {
  m_framebuffer.bindTexture(Specular, textureUnit);
}

void GBuffer::blitDepthTo(const Framebuffer &dst) const {
  m_framebuffer.blitDepthTo(dst);
}
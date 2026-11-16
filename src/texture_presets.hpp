#pragma once

#include "texture.hpp"

namespace TexturePresets {

constexpr TextureDesc HDR{
    .internalFormat = GL_RGB16F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
};

constexpr TextureDesc LogLuminance{
    .internalFormat = GL_R32F,
    .minFilter = GL_NEAREST_MIPMAP_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = true,
};

constexpr TextureDesc Diffuse{
    .internalFormat = GL_RGBA8,
    .minFilter = GL_LINEAR_MIPMAP_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_REPEAT,
    .wrapT = GL_REPEAT,
    .generateMipmaps = true,
    .sRGB = false, // For now, until I add gamma correction
};

constexpr TextureDesc Data{
    .internalFormat = GL_RGBA8,
    .minFilter = GL_LINEAR_MIPMAP_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_REPEAT,
    .wrapT = GL_REPEAT,
    .generateMipmaps = true,
    .sRGB = false,
};

} // namespace TexturePresets
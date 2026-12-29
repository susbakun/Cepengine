#pragma once

#include "mesh_desc.hpp"
#include "texture.hpp"

namespace TexturePresets {

constexpr TextureDesc Skybox{
    .target = GL_TEXTURE_CUBE_MAP,
    .internalFormat = GL_RGBA8,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .wrapR = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
    .sRGB = true,
};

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
    .sRGB = true,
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

constexpr TextureDesc AoTarget{
    .internalFormat = GL_R32F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_REPEAT,
    .wrapT = GL_REPEAT,
    .generateMipmaps = false,
};

constexpr TextureDesc Noise{
    .internalFormat = GL_RGB16F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_REPEAT,
    .wrapT = GL_REPEAT,
    .generateMipmaps = false,
};

constexpr TextureDesc OitAccum{
    .internalFormat = GL_RGBA16F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
};
constexpr TextureDesc OitReveal{
    .internalFormat = GL_R16F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
};

constexpr TextureDesc ShadowMap{
    .internalFormat = GL_DEPTH_COMPONENT24,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_BORDER,
    .wrapT = GL_CLAMP_TO_BORDER,
    .generateMipmaps = false,
    .borderColor = {1.0f, 0.0f, 0.0f, 0.0f}, // outside the map = far = lit
    .compareMode = GL_COMPARE_REF_TO_TEXTURE,
    .compareFunc = GL_LESS,
};

constexpr TextureDesc JitterTable{
    .target = GL_TEXTURE_3D,
    .internalFormat = GL_RGBA32F,
    .minFilter = GL_NEAREST,
    .magFilter = GL_NEAREST,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
};

constexpr TextureDesc ShadowCube{
    .target = GL_TEXTURE_CUBE_MAP,
    .internalFormat = GL_DEPTH_COMPONENT24,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .wrapR = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
    .compareMode = GL_COMPARE_REF_TO_TEXTURE,
    .compareFunc = GL_LESS,
};

constexpr TextureDesc ShadowCubeArray{
    .target = GL_TEXTURE_CUBE_MAP_ARRAY,
    .internalFormat = GL_DEPTH_COMPONENT24,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .wrapR = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
    .compareMode = GL_COMPARE_REF_TO_TEXTURE,
    .compareFunc = GL_LESS,
};

constexpr TextureDesc GlyphTexture{
    .target = GL_TEXTURE_2D,
    .internalFormat = GL_R8,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
};

constexpr TextureDesc WaterColor{
    .internalFormat = GL_RGBA16F,
    .minFilter = GL_LINEAR,
    .magFilter = GL_LINEAR,
    .wrapS = GL_CLAMP_TO_EDGE,
    .wrapT = GL_CLAMP_TO_EDGE,
    .generateMipmaps = false,
    .sRGB = false,
};

} // namespace TexturePresets

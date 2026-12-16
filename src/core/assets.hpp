#pragma once

#include "mesh.hpp"
#include "mesh_desc.hpp"
#include "mesh_helpers.hpp"
#include "model.hpp"
#include "noise_tex.hpp"
#include "random.hpp"
#include "text_renderer.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"

struct Assets {
  Random rand;

  TextRenderer textRenderer{"assets/fonts/Antonio-Regular.ttf", 48};

  Mesh rect{getQuad(1.0f)}; // full-screen quad
  Mesh particleQuad{getQuad(0.5f)};
  Mesh ground{getQuad(10.0f)};
  Mesh curve{getCurvePatch()};
  Mesh quadPatch{getQuadPatch()};
  Mesh point{getPoint()};
  Mesh teapotPatches{getTeapotPatches()};
  Mesh plane{getPlane(10.0f, 10.0f, 200, 200)};

  Model teapot{"assets/models/teapot.obj"};
  Model dragon{"assets/models/dragon.obj"};
  Model ogre{"assets/models/ogre.obj", MeshPresets::Adjacency};

  Texture whiteTex{"assets/textures/other/white.png", TexturePresets::Diffuse};
  Texture gnormalTex{"assets/textures/normal/general_normal.png",
                     TexturePresets::Data};

  Texture fireTex{"assets/textures/diffuse/fire.png", TexturePresets::Diffuse};
  Texture fountainTex{"assets/textures/diffuse/bluewater.png",
                      TexturePresets::Diffuse};
  Texture smokeTex{"assets/textures/diffuse/smoke.png",
                   TexturePresets::Diffuse};
  Texture flower{"assets/textures/diffuse/flower.png", TexturePresets::Diffuse};

  Texture ogre_t{"assets/textures/diffuse/ogre_diffuse.png",
                 TexturePresets::Diffuse};
  Texture ogre_n{"assets/textures/normal/ogre_normalmap.png",
                 TexturePresets::Data};
  Texture ogre_h{"assets/textures/height/ogre_heightmap.png",
                 TexturePresets::Data};

  Texture noiseTexture{NoiseTex::generate2DTex(200.0f, 0.5f, 512, 512, true)};
};
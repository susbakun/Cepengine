#pragma once

#include "animation.hpp"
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
  Mesh line{getLine()};
  Mesh teapotPatches{getTeapotPatches()};
  Mesh plane{getPlane(10.0f, 10.0f, 200, 200)};
  Mesh water{getQuad(1.0f)};

  std::shared_ptr<Texture> whiteTex{std::make_shared<Texture>(
      "assets/textures/other/white.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> gnormalTex{std::make_shared<Texture>(
      "assets/textures/normal/general_normal.png", TexturePresets::Data)};

  std::shared_ptr<Texture> fireTex{std::make_shared<Texture>(
      "assets/textures/diffuse/fire.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> fountainTex{std::make_shared<Texture>(
      "assets/textures/diffuse/bluewater.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> smokeTex{std::make_shared<Texture>(
      "assets/textures/diffuse/smoke.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> flower{std::make_shared<Texture>(
      "assets/textures/diffuse/flower.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> ogre_t{std::make_shared<Texture>(
      "assets/textures/diffuse/ogre_diffuse.png", TexturePresets::Diffuse)};

  std::shared_ptr<Texture> ogre_n{std::make_shared<Texture>(
      "assets/textures/normal/ogre_normalmap.png", TexturePresets::Data)};

  std::shared_ptr<Texture> ogre_h{std::make_shared<Texture>(
      "assets/textures/height/ogre_heightmap.png", TexturePresets::Data)};

  std::shared_ptr<Texture> noiseTexture{std::make_shared<Texture>(
      NoiseTex::generate2DTex(200.0f, 0.5f, 512, 512, true))};

  std::shared_ptr<Texture> dudvTexture{std::make_shared<Texture>(
      "assets/textures/other/dudv.png", TexturePresets::Data)};

  std::shared_ptr<Texture> waterNormalTex{std::make_shared<Texture>(
      "assets/textures/normal/water_normalmap.png", TexturePresets::Data)};

  Model teapot;
  Model dragon;
  Model ogre;
  Model payphone;
  Model bulb;
  Model vampire;
  Model sphere1;
  Model sphere2;
  Model buda;

  Animation danceAnimation;
  Animation punchAnimation;
  Animation walkAnimation;

  Assets()
      : teapot{"assets/models/teapot.obj", *this},
        dragon{"assets/models/dragon.obj", *this},
        ogre{"assets/models/ogre.obj", *this, MeshPresets::Adjacency},
        payphone{
            "assets/models/payphone/payphone_obj.obj",
            *this,
        },
        bulb{"assets/models/light/Lightbulb_General_Poly_OBJ.obj", *this},
        vampire{"assets/models/vampire/vampire.dae", *this},
        danceAnimation{"assets/models/vampire/vampire.dae", vampire},
        sphere1{"assets/models/sphere.obj", *this},
        sphere2{"assets/models/sphere.obj", *this},
        buda{"assets/models/buda/Catwalk Idle To Walk Forward.dae", *this},
        walkAnimation{"assets/models/buda/Catwalk Idle To Walk Forward.dae",
                      buda},
        punchAnimation{"assets/animations/punch.dae", buda} {
    teapot.setMaterialOverride(true);
    dragon.setMaterialOverride(true);
    ogre.setMaterialOverride(true);
    sphere1.setMaterialOverride(true);
    sphere2.setMaterialOverride(true);
  }
};

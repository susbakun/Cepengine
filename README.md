# shd4

A small OpenGL 4.1 playground for learning shader programming in modern C++.
It started as a way to work through the _OpenGL 4 Shading Language Cookbook_ and
grew into a small deferred renderer with a free-fly camera, model loading, HDR
post-processing, shadows, GPU particles, and a collection of lighting,
texturing, geometry, and tessellation techniques, organized into switchable
scenes.

## Features

**Lighting and texturing**

- Per-vertex and per-fragment Phong / Blinn-Phong lighting
- A point light and a spotlight (cutoff and exponent)
- Two-sided shading using `gl_FrontFacing`
- Flat shading and toon (cel) shading
- Distance fog
- Texturing with mipmaps and trilinear filtering
- Normal mapping in tangent space
- Parallax mapping, steep parallax mapping, and parallax self-shadowing
  (forward renderer only, see [Limitations](#limitations))
- Separable shader programs and program pipelines
- Uniform blocks (std140)

**Render pipeline**

- Deferred shading with a G-buffer (position, normal, albedo + shininess);
  lighting is evaluated once per screen pixel in view space
- Normal and parallax mapping evaluated in the geometry pass, so the lighting
  pass only reads the final perturbed normal
- Skybox (cubemap)
- HDR rendering (`RGB16F`) with tone mapping driven by the log-average
  luminance, read from the top mip level of a log-luminance texture
- Bloom: bright pass followed by a separable Gaussian blur
- Gamma correction at the end of the chain (colors are authored in sRGB and
  converted to linear, see [Conventions](#conventions))
- SSAO: 64-sample hemisphere kernel, 4x4 tiling noise texture, and a blur pass
  that removes the noise pattern
- Shadow mapping for the spotlight (2D depth map) and the point light (depth
  cube map, one pass per face), with front-face culling in the shadow passes
- Order-independent transparency with weighted blended OIT, shaded in a forward
  pass after the deferred lighting and merged over the lit scene

**Geometry and tessellation shaders**

- Point sprites (point to camera-facing textured quad)
- Wireframe overlay drawn in screen space using per-vertex edge distances
- Silhouette edges and toon shading using `triangles_adjacency` input
- Tessellated Bézier curve (`isolines`)
- Tessellated quad
- Tessellated bicubic Bézier patches (the Utah teapot built from control
  points), with a fixed or depth-based tessellation level

**GPU particles**

- Simulated in vertex shaders with transform feedback, ping-ponging between two
  buffer sets
- Fire, fountain, and smoke effects drawn as textured quads
- Instanced, lit, rotating teapots

**Engine pieces**

- Window and input wrapper around GLFW
- Free-fly camera (keyboard + mouse look + scroll zoom)
- Model loading through Assimp (meshes, node tree, materials, tangents)
- `GLSLProgram` helper that compiles, links, and sets uniforms by name; stages
  are picked from the file name (`.vert`, `.frag`, `.geom`, `.tcs`, `.tes`)
- `Framebuffer` with any number of color attachments and either a depth
  renderbuffer or a depth texture (used by the shadow maps), plus a depth blit
- `GBuffer` built on `Framebuffer`
- `Texture`, `Mesh`, `Model`, and `Material` classes
- Descriptor presets for textures (`TexturePresets`) and meshes (`MeshPresets`)

## Requirements

| Dependency                                   | Used for                                   |
| -------------------------------------------- | ------------------------------------------ |
| C++23 compiler (Clang)                       | language features such as `std::print`     |
| CMake 3.20+ and Ninja                        | build system                               |
| [GLFW](https://www.glfw.org/)                | window, context, input                     |
| [GLM](https://github.com/g-truc/glm)         | math                                       |
| [Assimp](https://github.com/assimp/assimp)   | model loading                              |
| [glad](https://gen.glad.sh/) (GL 4.1 core)   | OpenGL function loader, in `external/glad` |
| [stb_image](https://github.com/nothings/stb) | image loading (single header)              |

Developed on macOS (Apple Silicon). macOS supports OpenGL up to **4.1**, so the
project requests a 4.1 core, forward-compatible context and every shader uses
`#version 410`.

What that rules out, and how the project works around it:

- No `glTexStorage2D` (GL 4.2): textures use `glTexImage2D`.
- No atomic counters, image load/store, or shader storage buffers (GL 4.2/4.3),
  so linked-list OIT is not possible. Weighted blended OIT is used instead.
- No compute shaders, so particles use transform feedback.
- No `KHR_debug` or `glDebugMessageCallback`, see
  [Debugging notes](#debugging-notes-macos).
- Geometry and tessellation shaders are available (GL 3.2 and 4.0).

## Building

Install the dependencies (macOS / Homebrew):

```sh
brew install cmake ninja glfw glm assimp
```

Configure and build:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

Run **from the repository root**, because shader, model, and texture paths are
relative to the working directory:

```sh
./build/shd4
```

### Troubleshooting

- **`libz.tbd ... missing and no known rule to make it`**: a prebuilt Homebrew
  package recorded an SDK path that no longer exists on your machine. Reinstall
  with `brew reinstall --build-from-source assimp`, or patch the stale path in
  `assimpTargets.cmake` to plain `z`.
- **`undefined symbol _stbi_load`**: exactly one `.cpp` file must contain
  `#define STB_IMAGE_IMPLEMENTATION` before including `stb_image.h`.
- **Black or missing textures with a mipmap filter**: call `glGenerateMipmap`
  after uploading the image, and make sure the file path is correct.
- **`GL error 0x502` right at a draw call with a geometry or tessellation
  shader**: the draw mode must match the shader's input type. `points` needs
  `GL_POINTS`, `triangles_adjacency` needs `GL_TRIANGLES_ADJACENCY` (with an
  adjacency index buffer), and tessellation needs `GL_PATCHES`. Pick the right
  `MeshPresets` entry.
- **`GL error 0x502` or `0x501` reported far from its cause**: `glGetError` is
  sticky. The first `checkGL` after an error reports it, even if the bad call
  was much earlier. Add a `checkGL` after each statement to bisect.
- **Sprite, curve, or patch is invisible**: check that it is in front of the
  camera. A model at the origin with the camera also at the origin sits inside
  the near plane and is clipped.
- **Particles stay in a flat layer at the emitter**: check that every uniform
  name set in C++ matches the update shader. If `Lifetime` is left unset, it is
  zero and particles respawn before they can move.
- **Shadows missing**: the shadow pass viewport must match the shadow map size,
  the depth texture needs compare mode `GL_COMPARE_REF_TO_TEXTURE`, and the
  light's target must be where the objects are.
- **`FALLBACK ... SW vertex processing` in the console**: Apple's driver runs
  `isolines` tessellation on the CPU. It is only a performance notice and the
  output is correct.

## Controls

| Input           | Action               |
| --------------- | -------------------- |
| `W` `A` `S` `D` | Move the camera      |
| Mouse           | Look around          |
| Scroll wheel    | Zoom (field of view) |
| `Esc`           | Quit                 |

Switch scenes with the number row:

| Key | Scene                        |
| --- | ---------------------------- |
| `1` | Deferred: teapot and ground  |
| `2` | Particles: fire              |
| `3` | Particles: fountain          |
| `4` | Particles: smoke             |
| `5` | Particles: instanced teapots |
| `6` | Geometry: wireframe          |
| `7` | Geometry: silhouette         |
| `8` | Geometry: point sprite       |
| `9` | Tessellation: Bézier curve   |
| `0` | Tessellation: quad           |
| `-` | Tessellation: Bézier surface |
| `=` | Tessellation: depth-based    |

## Frame pipeline

This is the deferred scene's pipeline. Particle and geometry scenes draw
straight to the default framebuffer and skip it.

```
skybox ──> G-buffer ──> SSAO ──> SSAO blur ──> shadow maps ──> lighting ─┐
                                                                         │
  ┌──────────────────────────────────────────────────────────────────────┘
  │   (optional) forward draws ──> OIT accumulation ──> OIT composite
  ▼
bright pass ──> horizontal blur ──> vertical blur ─┐
        └──────> log-luminance ───────────────────┤
                                                  ▼
                                    tone map + gamma ──> screen
```

SSAO, lighting, compositing, and post-processing draw a full-screen quad, so
their cost does not depend on scene complexity. Geometry is drawn in the
skybox, G-buffer, shadow, forward, and transparent passes. `render` takes an
optional `forward` callback for objects that bypass the G-buffer and an
optional list of transparent drawables; both are depth tested against the
opaque geometry.

The G-buffer layout:

| Attachment | Format    | Contents                              |
| ---------- | --------- | ------------------------------------- |
| 0          | `RGB16F`  | view-space position                   |
| 1          | `RGB16F`  | view-space normal (after bump/normal) |
| 2          | `RGBA16F` | albedo in rgb, shininess in alpha     |

Pixels with a zero normal are treated as empty, so the lighting pass discards
them and the skybox underneath stays visible.

## Project layout

```
shd4/
├── CMakeLists.txt
├── external/glad/   generated OpenGL 4.1 core loader
├── shaders/         GLSL shaders
├── assets/
│   ├── models/      .obj files
│   └── textures/    diffuse, normal, and height maps, skybox faces
└── src/
    ├── main.cpp     entry point
    ├── core/        engine loop and scene switching, window, camera, assets,
    │                frame context
    ├── gfx/         shader programs, framebuffers, G-buffer, materials,
    │                textures and presets, noise textures
    ├── mesh/        meshes, MeshPresets, mesh helpers, Assimp models,
    │                teapot patch data
    ├── rendering/   deferred renderer, skybox, scene lights
    ├── particles/   particle data and transform feedback system
    ├── scenes/      scene interface, deferred, particle, and geometry scenes
    └── utils/       math, random sampling, checkGL
```

Every folder under `src/` is on the include path, so includes use bare file
names.

## Conventions

**Vertex layout.** Meshes use one interleaved buffer with 12 floats per vertex:

| Attribute                      | Location | Floats |
| ------------------------------ | -------- | ------ |
| Position                       | 0        | 3      |
| Normal                         | 1        | 3      |
| Texture coordinates            | 2        | 2      |
| Tangent (xyz) + handedness (w) | 3        | 4      |

Point and patch meshes use the same layout and leave unused attributes at zero.
Adjacency meshes keep this vertex buffer but use an index buffer with six
indices per triangle (`v0, adj, v1, adj, v2, adj`), built by `buildAdjacency`.

**Particles.** Update shaders write their outputs through transform feedback
into separate buffers. Uniform names in C++ must match the shader exactly
(`Lifetime`, `DeltaT`, `Accel`, `SpawnRadius`).

**Color space.** All lighting is done in linear space and the gamma curve is
applied once, in the tone-map pass.

- Color textures are loaded as sRGB (`TexturePresets::Diffuse`), so the GPU
  linearizes them when sampled.
- Normal and height maps are loaded as linear data (`TexturePresets::Data`).
- Material colors are stored in linear values. A color picked by eye should be
  raised to the power 2.2 first.

**Material uniforms.** `Material.K` (color), `Material.Shininess`, and
`Material.Alpha` (opacity, used by the transparent pass).

**Mesh presets (`MeshPresets`).**

| Preset          | Draw mode                  | Use                          |
| --------------- | -------------------------- | ---------------------------- |
| `Surface`       | `GL_TRIANGLES`             | ordinary geometry            |
| `Adjacency`     | `GL_TRIANGLES_ADJACENCY`   | silhouette edges             |
| `Points`        | `GL_POINTS`                | point sprites                |
| `QuadPatch`     | `GL_PATCHES` (4 vertices)  | curves and quad tessellation |
| `TrianglePatch` | `GL_PATCHES` (3 vertices)  | triangle tessellation        |
| `SurfacePatch`  | `GL_PATCHES` (16 vertices) | bicubic Bézier surfaces      |

**Texture presets (`TexturePresets`)** are named by role, not by format:
`HDR`, `LogLuminance`, `Diffuse`, `Data`, `AoTarget`, `Noise`, `OitAccum`,
`OitReveal`, and `ShadowMap`.

**Uniform helpers.** `GLSLProgram` keeps uniform uploads split by how often the
data changes, so each pass calls only what it needs:

| Function                        | When                       | Sets                                          |
| ------------------------------- | -------------------------- | --------------------------------------------- |
| `setCameraUniforms(proj, view)` | once per frame             | `ProjectionMatrix`, `ViewMatrix`              |
| `setObjectUniforms(...)`        | once per draw              | model, model-view, MVP, normal matrices       |
| `setLightUniforms(view)`        | once per frame             | light positions in view space, `ShadowMatrix` |
| `setShadowUniforms(vp, model)`  | once per draw, shadow pass | `LightMVP`                                    |

`setLightConstants()` sets the fixed light colors and the spot exponent and
cutoff. Call it once on every program that does lighting.

## Limitations

- Parallax self-shadowing needs the light direction, so it only exists in the
  forward shaders, not in the deferred path.
- Particle and geometry scenes skip the HDR, bloom, and tone-mapping chain.
- Transparent objects are shaded in a separate forward pass. They do not write
  to the G-buffer, so they receive no SSAO.
- Weighted blended OIT is an approximation. Layers with very different colors
  at similar depths can blend incorrectly.
- Models drawn with `MeshPresets::Adjacency` or a patch preset can only be drawn
  by programs whose shaders expect that primitive type.

## Debugging notes (macOS)

macOS has no `KHR_debug` / `glDebugMessageCallback` and RenderDoc does not run
there, so debugging relies on:

- a `checkGL("where")` helper that drains `glGetError` at checkpoints
- shader compile, link, and (optionally) pipeline validation logs
- `glValidateProgram` before a draw to find state and sampler mismatches
- visual debugging in shaders, such as outputting normals, UVs, light vectors,
  the SSAO factor, or the shadow factor as colors

## Credits

- Techniques follow the _OpenGL 4 Shading Language Cookbook_.
- Weighted blended OIT follows McGuire and Bavoil.
- Teapot patch data (`teapotdata.hpp`) is from Mark J. Kilgard's GLUT, copyright
  Silicon Graphics, Inc. The original copyright notice is kept in that file.

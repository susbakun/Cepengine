# shd4

A small OpenGL 4.1 playground for learning shader programming in modern C++.
It started as a way to work through the _OpenGL 4 Shading Language Cookbook_ and
grew into a tiny renderer with a free-fly camera, model loading, and a collection
of lighting and texturing techniques.

## Features

**Rendering techniques**

- Per-vertex and per-fragment Phong / Blinn-Phong lighting
- Multiple point lights and a spotlight (cutoff and exponent)
- Two-sided shading using `gl_FrontFacing`
- Flat shading and toon (cel) shading
- Distance fog
- Texturing with mipmaps and trilinear filtering
- Normal mapping in tangent space
- Parallax mapping, steep parallax mapping, and parallax self-shadowing
- Separable shader programs and program pipelines
- Uniform blocks (std140)

**Engine pieces**

- Window and input wrapper around GLFW
- Free-fly camera (keyboard + mouse look + scroll zoom)
- Model loading through Assimp (meshes, node tree, materials, tangents)
- `GLSLProgram` helper that compiles, links, and sets uniforms by name
- `Texture`, `Mesh`, `Model`, and `Material` classes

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

## Controls

| Input           | Action               |
| --------------- | -------------------- |
| `W` `A` `S` `D` | Move the camera      |
| Mouse           | Look around          |
| Scroll wheel    | Zoom (field of view) |
| `Esc`           | Quit                 |

## Project layout

```
shd4/
├── CMakeLists.txt
├── external/glad/         generated OpenGL 4.1 core loader
├── shaders/               GLSL vertex and fragment shaders
├── assets/
│   ├── models/            .obj files
│   └── textures/          diffuse, normal, and height maps
└── src/
    ├── main.cpp           scene setup and render loop
    ├── window.*           GLFW window, input callbacks
    ├── camera.*           free-fly camera
    ├── glslprogram.*      shader compile/link/uniform helper
    ├── model.* mesh.*     Assimp loading, GPU buffers
    ├── texture.*          stb_image upload, filtering
    └── material.hpp       Ka / Kd / Ks / shininess
```

## Vertex layout

Meshes use one interleaved buffer with 12 floats per vertex:

| Attribute                      | Location | Floats |
| ------------------------------ | -------- | ------ |
| Position                       | 0        | 3      |
| Normal                         | 1        | 3      |
| Texture coordinates            | 2        | 2      |
| Tangent (xyz) + handedness (w) | 3        | 4      |

## Debugging notes (macOS)

macOS has no `KHR_debug` / `glDebugMessageCallback` and RenderDoc does not run
there, so debugging relies on:

- a `checkGL("where")` helper that drains `glGetError` at checkpoints
- shader compile, link, and (optionally) pipeline validation logs
- visual debugging in shaders, such as outputting normals, UVs, or light vectors
  as colors

## Credits

- Techniques follow the _OpenGL 4 Shading Language Cookbook_.

# Cepengine

Cepengine is a small C++23/OpenGL 4.1 rendering engine and demo project.

<img width="1966" height="1246" alt="Screenshot 2026-12-28 at 9 59 18 PM" src="https://github.com/user-attachments/assets/1f9b2d86-7d43-42ee-b0d7-098ad416ee6c" />


## Features

- Deferred rendering with a G-buffer
- Shadow mapping, SSAO, bloom, HDR lighting, and tone mapping
- Skeletal animation with animation blending
- Physics simulation, collision shapes, and ray picking
- First-person camera controls
- Fire, fountain, smoke, instanced teapot, and wave particle effects
- Wireframe, silhouette, point sprite, Bézier curve, and tessellation demos
- Model loading, textured materials, skyboxes, rain, and spatial audio
- Dear ImGui controls and scene selection

## Dependencies

Required to build:

- C++23-compatible compiler
- CMake 3.20 or newer
- Ninja
- OpenGL 4.1
- GLFW
- GLM
- Assimp
- FreeType

The following libraries are included in `external/`:

- glad
- Dear ImGui and ImGuizmo
- meshoptimizer
- miniaudio
- stb

## Build

Install the required packages on macOS with Homebrew:

```sh
brew install cmake ninja glfw glm assimp freetype
```

Configure and build:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

Run the executable from the repository root so that its asset paths resolve correctly:

```sh
./build/shd4
```

## Controls

- `W`, `A`, `S`, `D`: Move
- Mouse: Look around
- `Tab`: Toggle between camera and UI controls
- `F`: Toggle the spotlight
- `Esc`: Quit

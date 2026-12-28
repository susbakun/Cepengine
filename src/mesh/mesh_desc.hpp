#pragma once

#include <glad/gl.h>

struct MeshDesc {
  GLenum drawMode{GL_TRIANGLES};
  GLint patchVertices{0}; // only used with GL_PATCHES
};

namespace MeshPresets {

constexpr MeshDesc Surface{}; // ordinary triangles

constexpr MeshDesc Adjacency{
    .drawMode = GL_TRIANGLES_ADJACENCY,
};

constexpr MeshDesc Points{
    .drawMode = GL_POINTS,
};

constexpr MeshDesc Lines{
    .drawMode = GL_LINES,
};

constexpr MeshDesc QuadPatch{
    .drawMode = GL_PATCHES,
    .patchVertices = 4,
};

constexpr MeshDesc TrianglePatch{
    .drawMode = GL_PATCHES,
    .patchVertices = 3,
};

constexpr MeshDesc SurfacePatch{
    .drawMode = GL_PATCHES,
    .patchVertices = 16, // 4×4 control points: one bicubic Bézier patch
};

} // namespace MeshPresets

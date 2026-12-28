#include "mesh_helpers.hpp"
#include "mesh.hpp"
#include "mesh_desc.hpp"
#include "teapotdata.hpp"

#include <array>
#include <glm/glm.hpp>
#include <map>

// Patches
Mesh getCurvePatch() {
  std::vector<Vertex> vertices(4);

  const glm::vec2 pts[4]{
      {-1.0f, -1.0f}, {-0.5f, 1.0f}, {0.5f, -1.0f}, {1.0f, 1.0f}};

  for (int i{}; i < 4; i++) {
    vertices[i].position = glm::vec3{pts[i], 0.0f};
  }

  std::vector<GLuint> indices{0, 1, 2, 3};

  return Mesh{vertices, indices, MeshPresets::QuadPatch};
}

Mesh getQuadPatch() {
  const glm::vec2 corners[4]{
      {-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};

  std::vector<Vertex> vertices(4);

  for (int i{}; i < 4; i++) {
    vertices[i].position = glm::vec3{corners[i], 0.0f};
  }

  std::vector<GLuint> indices{0, 1, 2, 3};

  return Mesh{vertices, indices, MeshPresets::QuadPatch};
}

Mesh getTeapotPatches() {
  using namespace TeapotData;

  std::vector<Vertex> vertices;
  std::vector<GLuint> indices;
  GLuint next{0};

  auto addPatch = [&](const glm::vec3(&cp)[4][4]) {
    for (int j{}; j < 4; j++) {
      for (int k{}; k < 4; k++) {
        Vertex vertex{};
        vertex.position = cp[j][k];

        vertices.push_back(vertex);
        indices.push_back(next++);
      }
    }
  };

  const int patchCount{static_cast<int>(std::size(patchdata))};

  for (int i{}; i < patchCount; i++) {
    glm::vec3 p[4][4], q[4][4], r[4][4], s[4][4];

    for (int j{}; j < 4; j++) {
      for (int k{}; k < 4; k++) {
        const float *c{cpdata[patchdata[i][j * 4 + k]]};
        const glm::vec3 v{c[0], c[1], c[2]};

        p[j][k] = v;
        q[j][3 - k] = {v.x, -v.y, v.z};
        r[3 - j][k] = {-v.x, v.y, v.z};
        s[3 - j][3 - k] = {-v.x, -v.y, v.z};
      }
    }

    addPatch(p);
    addPatch(q);

    if (i < 6) {
      addPatch(r);
      addPatch(s);
    }
  }

  return Mesh{vertices, indices, MeshPresets::SurfacePatch};
}
// Mesh
Mesh getPoint() {
  std::vector<Vertex> vertices(1);
  std::vector<GLuint> indices{0};

  return Mesh{vertices, indices, MeshPresets::Points};
}

Mesh getLine() {
  std::vector<Vertex> vertices(2);

  vertices[0].position = glm::vec3{0.0f, 0.0f, 0.0f};
  vertices[1].position = glm::vec3{0.0f, 1.0f, 0.0f};

  std::vector<GLuint> indices{0, 1};

  return Mesh{vertices, indices, MeshPresets::Lines};
}

Mesh getQuad(float halfSize, float uvRepeat) {
  const float s = halfSize;

  const glm::vec3 normal{0.0f, 0.0f, 1.0f};
  const glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};

  std::vector<Vertex> vertices{
      // Position          Normal  TexCoords              Tangent
      {{-s, -s, 0.0f}, normal, {0.0f, 0.0f}, tangent},
      {{s, -s, 0.0f}, normal, {uvRepeat, 0.0f}, tangent},
      {{s, s, 0.0f}, normal, {uvRepeat, uvRepeat}, tangent},
      {{-s, s, 0.0f}, normal, {0.0f, uvRepeat}, tangent}};

  std::vector<GLuint> indices{0, 1, 2, 0, 2, 3};

  return Mesh{vertices, indices, MeshPresets::Surface};
}

Mesh getPlane(float xSize, float zSize, int xDivs, int zDivs) {
  std::vector<Vertex> vertices;
  vertices.reserve((xDivs + 1) * (zDivs + 1));

  for (int z{}; z <= zDivs; z++) {
    for (int x{}; x <= xDivs; x++) {
      const float fx{static_cast<float>(x) / xDivs};
      const float fz{static_cast<float>(z) / zDivs};

      vertices.push_back(
          Vertex{{(fx - 0.5f) * xSize, 0.0f, (fz - 0.5f) * zSize},
                 {0.0f, 1.0f, 0.0f},
                 {fx, fz},
                 {1.0f, 0.0f, 0.0f, 1.0f}});
    }
  }

  std::vector<GLuint> indices;
  indices.reserve(xDivs * zDivs * 6);

  const GLuint row{static_cast<GLuint>(xDivs + 1)};

  for (int z{}; z < zDivs; z++) {
    for (int x{}; x < xDivs; x++) {
      const GLuint i0{z * row + x};
      const GLuint i1{i0 + 1};
      const GLuint i2{i0 + row};
      const GLuint i3{i2 + 1};

      // Counter-clockwise when viewed from above (+Y)
      indices.insert(indices.end(), {i0, i2, i1, i1, i2, i3});
    }
  }

  return Mesh{vertices, indices, MeshPresets::Surface};
}

// Utils
std::vector<GLuint> buildAdjacency(const std::vector<Vertex> &verts,
                                   const std::vector<GLuint> &idx) {

  // Weld vertices that share a position
  std::map<std::array<float, 3>, GLuint> canon;

  auto weld = [&](GLuint i) {
    const auto &pos = verts[i].position;

    std::array<float, 3> p{pos.x, pos.y, pos.z};

    return canon.try_emplace(p, i).first->second;
  };

  // Directed edge (welded) -> opposite vertex
  std::map<std::pair<GLuint, GLuint>, GLuint> opposite;

  for (std::size_t t{}; t < idx.size(); t += 3) {
    GLuint i0{idx[t]};
    GLuint i1{idx[t + 1]};
    GLuint i2{idx[t + 2]};

    GLuint a{weld(i0)};
    GLuint b{weld(i1)};
    GLuint c{weld(i2)};

    opposite[{a, b}] = i2;
    opposite[{b, c}] = i0;
    opposite[{c, a}] = i1;
  }

  std::vector<GLuint> out;
  out.reserve(idx.size() * 2);

  for (std::size_t t{}; t < idx.size(); t += 3) {
    GLuint i0{idx[t]};
    GLuint i1{idx[t + 1]};
    GLuint i2{idx[t + 2]};

    GLuint a{weld(i0)};
    GLuint b{weld(i1)};
    GLuint c{weld(i2)};

    auto adj = [&](GLuint u, GLuint v, GLuint fallback) {
      auto it{opposite.find({v, u})};

      return it == opposite.end() ? fallback : it->second;
    };

    out.insert(out.end(),
               {i0, adj(a, b, i2), i1, adj(b, c, i0), i2, adj(c, a, i1)});
  }

  return out;
}

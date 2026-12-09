#include "mesh_helpers.hpp"
#include "mesh.hpp"
#include "mesh_desc.hpp"
#include "particle.hpp"
#include "teapotdata.hpp"

#include <array>
#include <glm/glm.hpp>
#include <map>

// Patches
Mesh getCurvePatch() {
  // 4 vertices × 12 floats; only the position matters here
  std::vector<GLfloat> v(4 * 12, 0.0f);
  const float pts[4][2]{
      {-1.0f, -1.0f}, {-0.5f, 1.0f}, {0.5f, -1.0f}, {1.0f, 1.0f}};
  for (int i{}; i < 4; i++) {
    v[i * 12 + 0] = pts[i][0];
    v[i * 12 + 1] = pts[i][1];
  }
  std::vector<GLuint> idx{0, 1, 2, 3};
  return Mesh{v, idx, MeshPresets::QuadPatch};
}

Mesh getQuadPatch() {
  // Corners in counter-clockwise order, matching your array:
  // (-1,-1), (1,-1), (1,1), (-1,1)
  const float corners[4][2]{
      {-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};

  std::vector<GLfloat> vertices(
      4 * 12, 0.0f); // 12 floats per vertex, as for every mesh
  for (int i{}; i < 4; i++) {
    vertices[i * 12 + 0] = corners[i][0]; // x
    vertices[i * 12 + 1] = corners[i][1]; // y (z, normal, uv, tangent stay 0)
  }

  std::vector<GLuint> indices{0, 1, 2, 3};
  return Mesh{vertices, indices, MeshPresets::QuadPatch};
}

Mesh getTeapotPatches() {
  using namespace TeapotData;

  std::vector<GLfloat> vertices;
  std::vector<GLuint> indices;
  GLuint next{0};

  auto addPatch = [&](const glm::vec3(&cp)[4][4]) {
    for (int j{}; j < 4; j++) {
      for (int k{}; k < 4; k++) {
        vertices.insert(vertices.end(), {cp[j][k].x, cp[j][k].y, cp[j][k].z});
        vertices.insert(vertices.end(), 9, 0.0f); // normal, uv, tangent unused
        indices.push_back(next++);
      }
    }
  };

  const int patchCount{static_cast<int>(std::size(patchdata))}; // 10

  for (int i{}; i < patchCount; i++) {
    glm::vec3 p[4][4], q[4][4], r[4][4], s[4][4];

    for (int j{}; j < 4; j++) {
      for (int k{}; k < 4; k++) {
        const float *c{cpdata[patchdata[i][j * 4 + k]]};
        const glm::vec3 v{c[0], c[1], c[2]};

        p[j][k] = v;                         // original
        q[j][3 - k] = {v.x, -v.y, v.z};      // mirrored in y
        r[3 - j][k] = {-v.x, v.y, v.z};      // mirrored in x
        s[3 - j][3 - k] = {-v.x, -v.y, v.z}; // mirrored in x and y
      }
    }

    addPatch(p);
    addPatch(q);
    if (i < 6) { // rim, body, lid, bottom: all four quadrants
      addPatch(r);
      addPatch(s);
    }
  }

  return Mesh{vertices, indices, MeshPresets::SurfacePatch};
}

// Mesh
Mesh getPoint() {
  std::vector<GLfloat> vertices(12, 0.0f); // one vertex, all attributes zero
  std::vector<GLuint> indices = {0};

  return Mesh{vertices, indices, MeshPresets::Points};
}

Mesh getQuad(float halfSize, float uvRepeat) {
  const float s = halfSize;

  // clang-format off
  // position (3)    normal (3)      uv (2)               tangent (4)
  std::vector<GLfloat> vertices = {
      -s, -s, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,     0.0f,     1.0f, 0.0f, 0.0f, 1.0f,  // bottom-left
       s, -s, 0.0f,  0.0f, 0.0f, 1.0f,  uvRepeat, 0.0f,     1.0f, 0.0f, 0.0f, 1.0f,  // bottom-right
       s,  s, 0.0f,  0.0f, 0.0f, 1.0f,  uvRepeat, uvRepeat, 1.0f, 0.0f, 0.0f, 1.0f,  // top-right
      -s,  s, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,     uvRepeat, 1.0f, 0.0f, 0.0f, 1.0f,  // top-left
  };
  // clang-format on

  std::vector<GLuint> indices = {
      0, 1, 2, // counter-clockwise on screen
      0, 2, 3,
  };

  return Mesh{vertices, indices, MeshPresets::Surface};
}

Mesh getPlane(float xSize, float zSize, int xDivs, int zDivs) {
  std::vector<GLfloat> vertices;
  vertices.reserve((xDivs + 1) * (zDivs + 1) * 12);

  for (int z{}; z <= zDivs; z++) {
    for (int x{}; x <= xDivs; x++) {
      const float fx{static_cast<float>(x) / xDivs};
      const float fz{static_cast<float>(z) / zDivs};
      // position           normal         uv       tangent
      vertices.insert(vertices.end(),
                      {(fx - 0.5f) * xSize, 0.0f, (fz - 0.5f) * zSize, 0.0f,
                       1.0f, 0.0f, fx, fz, 1.0f, 0.0f, 0.0f, 1.0f});
    }
  }

  std::vector<GLuint> indices;
  indices.reserve(xDivs * zDivs * 6);
  const GLuint row{static_cast<GLuint>(xDivs + 1)};
  for (int z{}; z < zDivs; z++) {
    for (int x{}; x < xDivs; x++) {
      const GLuint i0{z * row + x}, i1{i0 + 1}, i2{i0 + row}, i3{i2 + 1};
      // counter-clockwise when viewed from above (+y)
      indices.insert(indices.end(), {i0, i2, i1, i1, i2, i3});
    }
  }

  return Mesh{vertices, indices, MeshPresets::Surface};
}

// Particles
Mesh getFountainParticles(int nParticles, float lifetime,
                          const glm::vec3 &dir) {
  const glm::mat3 emitterBasis{Particle::makeArbitraryBasis(dir)};
  const auto data{
      Particle::makeFountainData(nParticles, lifetime, emitterBasis)};
  Mesh particles{getQuad(0.5f)};
  particles.addInstanceBuffer(4, 3, data.initVel);
  particles.addInstanceBuffer(5, 1, data.startTime);

  return particles;
}

// Utils
std::vector<GLuint> buildAdjacency(const std::vector<GLfloat> &verts,
                                   int stride, const std::vector<GLuint> &idx) {
  // Weld vertices that share a position
  std::map<std::array<float, 3>, GLuint> canon;
  auto weld = [&](GLuint i) {
    std::array<float, 3> p{verts[i * stride], verts[i * stride + 1],
                           verts[i * stride + 2]};
    return canon.try_emplace(p, i).first->second;
  };

  // directed edge (welded) -> the opposite vertex
  std::map<std::pair<GLuint, GLuint>, GLuint> opposite;
  for (std::size_t t{}; t < idx.size(); t += 3) {
    GLuint i0{idx[t]}, i1{idx[t + 1]}, i2{idx[t + 2]};
    GLuint a{weld(i0)}, b{weld(i1)}, c{weld(i2)};
    opposite[{a, b}] = i2;
    opposite[{b, c}] = i0;
    opposite[{c, a}] = i1;
  }

  std::vector<GLuint> out;
  out.reserve(idx.size() * 2);
  for (std::size_t t{}; t < idx.size(); t += 3) {
    GLuint i0{idx[t]}, i1{idx[t + 1]}, i2{idx[t + 2]};
    GLuint a{weld(i0)}, b{weld(i1)}, c{weld(i2)};

    // Neighbor across edge u->v has the reversed edge v->u.
    // On a boundary there is no neighbor, so fall back to our own vertex.
    auto adj = [&](GLuint u, GLuint v, GLuint fallback) {
      auto it{opposite.find({v, u})};
      return it == opposite.end() ? fallback : it->second;
    };

    out.insert(out.end(),
               {i0, adj(a, b, i2), i1, adj(b, c, i0), i2, adj(c, a, i1)});
  }
  return out;
}

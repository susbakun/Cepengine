#pragma once

#include "mesh.hpp"

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

// Patches
Mesh getCurvePatch();
Mesh getQuadPatch();
Mesh getTeapotPatches();

// Mesh
Mesh getPoint();
Mesh getLine();
Mesh getQuad(float halfSize = 1.0f, float uvRepeat = 1.0f);
Mesh getPlane(float xSize, float zSize, int xDivs, int zDivs);

// Utils
std::vector<GLuint> buildAdjacency(const std::vector<Vertex> &verts,
                                   const std::vector<GLuint> &idx);

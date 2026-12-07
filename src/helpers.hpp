#pragma once

#include "mesh.hpp"
#include <glad/gl.h>
#include <vector>

Mesh getQuad(float halfSize = 1.0f, float uvRepeat = 1.0f);
Mesh getPlane(float xSize, float zSize, int xDivs, int zDivs);
Mesh getPoint();
Mesh getCurvePatch();
Mesh getQuadPatch();
Mesh getTeapotPatches();
float gauss(float x, float sigma2);
std::vector<GLuint> buildAdjacency(const std::vector<GLfloat> &verts,
                                   int stride, const std::vector<GLuint> &idx);

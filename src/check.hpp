#pragma once

#include <glad/gl.h>
#include <iostream>

inline void checkGL(const char *where) {
  GLenum err;
  while ((err = glGetError()) != GL_NO_ERROR) {
    std::cerr << "GL error 0x" << std::hex << err << std::dec
              << " at: " << where << "\n";
  }
}
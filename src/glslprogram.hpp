#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <initializer_list>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

class GLSLProgramException : public std::runtime_error {
public:
  GLSLProgramException(const std::string &msg) : std::runtime_error{msg} {}
};

namespace GLSLShaderInfo {
enum GLSLShaderType {
  VERTEX = GL_VERTEX_SHADER,
  FRAGMENT = GL_FRAGMENT_SHADER,
  GEOMETRY = GL_GEOMETRY_SHADER,
  TESS_CONTROL = GL_TESS_CONTROL_SHADER,
  TESS_EVAL = GL_TESS_EVALUATION_SHADER,
};
}

class GLSLProgram {
public:
  GLSLProgram(std::initializer_list<const char *> files,
              std::initializer_list<const char *> feedbackVaryings = {});

  // make it non-copyable
  GLSLProgram(const GLSLProgram &) = delete;
  GLSLProgram &operator=(const GLSLProgram &) = delete;

  void compileShader(const std::string &fileName);
  void compileShader(const std::string &fileName,
                     GLSLShaderInfo::GLSLShaderType type);

  void link();
  void validate();
  void use();

  int getHandle();
  bool isLinked();

  void setUniform(const std::string &name, float x, float y, float z);
  void setUniform(const std::string &name, const glm::vec2 &v);
  void setUniform(const std::string &name, const glm::vec3 &v);
  void setUniform(const std::string &name, const glm::vec4 &v);
  void setUniform(const std::string &name, const glm::mat3 &m);
  void setUniform(const std::string &name, const glm::mat4 &m);
  void setUniform(const std::string &name, int val);
  void setUniform(const std::string &name, bool val);
  void setUniform(const std::string &name, float val);
  void setUniform(const std::string &name, GLuint val);

  void setCameraUniforms(const glm::mat4 &projectionMatrix,
                         const glm::mat4 &viewMatrix);
  void setObjectUniforms(const glm::mat4 &projectionMatrix,
                         const glm::mat4 &viewMatrix,
                         const glm::mat4 &modelMatrix);
  void setLightUniforms(const glm::mat4 &view);
  void setLightConstants();
  void setShadowUniforms(const glm::mat4 &lightVP, const glm::mat4 &model);

  void setFeedbackVaryings(const std::vector<const char *> &names);

  void findUniformLocations();

  ~GLSLProgram();

private:
  GLuint m_handle{0};
  bool m_linked{false};
  std::map<std::string, int> m_uniformLocations;

  GLint getUniformLocation(const std::string &name);
  void detachAndDeleteShaderObjects();
  bool fileExists(const std::string &fileName);
  std::string getExtention(const std::string &fileName);
};
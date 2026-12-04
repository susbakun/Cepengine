#include "glslprogram.hpp"
#include "scene_lights.hpp"
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

float angle = 47.0f;

namespace GLSLShaderInfo {
std::map<std::string, GLSLShaderType> extensions = {
    {".vs", GLSLShaderType::VERTEX},
    {".vert", GLSLShaderType::VERTEX},
    {"_vert.glsl", GLSLShaderType::VERTEX},
    {".vert.glsl", GLSLShaderType::VERTEX},
    {".gs", GLSLShaderType::GEOMETRY},
    {".geom", GLSLShaderType::GEOMETRY},
    {".geom.glsl", GLSLShaderType::GEOMETRY},
    {".tcs", GLSLShaderType::TESS_CONTROL},
    {".tcs.glsl", GLSLShaderType::TESS_CONTROL},
    {".tes", GLSLShaderType::TESS_EVAL},
    {".tes.glsl", GLSLShaderType::TESS_EVAL},
    {".fs", GLSLShaderType::FRAGMENT},
    {".frag", GLSLShaderType::FRAGMENT},
    {"_frag.glsl", GLSLShaderType::FRAGMENT},
    {".frag.glsl", GLSLShaderType::FRAGMENT},
};
}

GLSLProgram::GLSLProgram() : handle{0}, linked{false} {}

GLSLProgram::~GLSLProgram() {
  if (handle == 0)
    return;
  detachAndDeleteShaderObjects();
  // Delete the program
  glDeleteProgram(handle);
}

void GLSLProgram::detachAndDeleteShaderObjects() {
  // Detach and delete the shader objects (if they're not already removed)
  GLint numShaders{0};
  glGetProgramiv(handle, GL_ATTACHED_SHADERS, &numShaders);
  std::vector<GLuint> shaders(numShaders);
  glGetAttachedShaders(handle, numShaders, nullptr, shaders.data());
  for (const auto shader : shaders) {
    glDetachShader(handle, shader);
    glDeleteShader(shader);
  }
}

void GLSLProgram::compileShader(const std::string &fileName) {
  std::string ext{getExtention(fileName)};
  GLSLShaderInfo::GLSLShaderType type{GLSLShaderInfo::GLSLShaderType::VERTEX};
  auto it{GLSLShaderInfo::extensions.find(ext)};

  if (it != GLSLShaderInfo::extensions.end()) {
    type = it->second;
  } else {
    std::string msg{"Unrecognized extension " + ext};
    throw GLSLProgramException{msg};
  }

  // Pass the discovered type along the file name
  compileShader(fileName, type);
}

std::string GLSLProgram::getExtention(const std::string &fileName) {
  std::size_t dotLoc{fileName.find_last_of(".")};

  if (dotLoc != std::string::npos) {
    std::string ext{fileName.substr(dotLoc)};
    if (ext == ".glsl") {
      std::size_t loc{fileName.find_last_of(".", dotLoc - 1)};

      if (loc == std::string::npos) {
        loc = fileName.find_last_of("_", dotLoc - 1);
      }

      if (loc != std::string::npos) {
        return fileName.substr(loc);
      }
    } else {
      return ext;
    }
  }

  return "";
}

void GLSLProgram::compileShader(const std::string &fileName,
                                GLSLShaderInfo::GLSLShaderType type) {
  if (!fileExists(fileName)) {
    std::string message{std::format("Shader: {} not found", fileName)};
    throw GLSLProgramException{message};
  }

  if (handle <= 0) {
    handle = glCreateProgram();
    if (handle == 0) {
      throw GLSLProgramException{"Unable to create shader program."};
    }
  }

  std::ifstream fs{fileName};
  if (!fs.is_open()) {
    throw GLSLProgramException{"Failed to open the file: "};
  }

  fs.seekg(0, std::ios::end);
  auto fileSize{fs.tellg()};
  fs.seekg(0, std::ios::beg);

  std::string shaderString(static_cast<std::size_t>(fileSize), '\0');

  if (!fs.read(shaderString.data(), fileSize)) {
    std::string msg{std::format("Failed to read the file: {}", fileName)};
    throw GLSLProgramException{msg};
  };

  GLuint shader{glCreateShader(type)};
  if (shader == 0) {
    throw GLSLProgramException("Error creating vertex shader.");
  }

  const GLchar *codeArray[]{shaderString.c_str()};
  glShaderSource(shader, 1, codeArray, nullptr);
  glCompileShader(shader);
  GLint result;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &result);

  if (result == GL_FALSE) {
    std::string msg{"shader compilation failed!"};

    // Get and print the info log
    GLint logLen;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetShaderInfoLog(shader, logLen, &written, log.data());
      msg += log;
    }

    throw GLSLProgramException{msg};
  } else {
    // Compile succeded, attach shader
    glAttachShader(handle, shader);
  }
}

void GLSLProgram::link() {
  if (linked)
    return;
  if (handle <= 0)
    throw GLSLProgramException{"Program has not been compiled."};

  glLinkProgram(handle);

  GLint status;
  std::string msg{};
  glGetProgramiv(handle, GL_LINK_STATUS, &status);
  if (status == GL_FALSE) {
    msg += "Program linking failed!\n";

    // Get and print the info log
    GLint logLen;
    glGetProgramiv(handle, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetProgramInfoLog(handle, logLen, &written, log.data());
      msg += log;
    }
  } else {
    findUniformLocations();
    linked = true;
  }

  detachAndDeleteShaderObjects();

  if (status == GL_FALSE)
    throw GLSLProgramException{msg};
}

void GLSLProgram::findUniformLocations() {
  uniformLocations.clear();

  GLint numOfUniforms{0};
  GLint maxLen;

  glGetProgramiv(handle, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLen);
  glGetProgramiv(handle, GL_ACTIVE_UNIFORMS, &numOfUniforms);

  std::string name(maxLen, ' ');
  for (int i{}; i < numOfUniforms; i++) {
    GLint size;
    GLenum type;
    GLsizei written;

    glGetActiveUniform(handle, i, maxLen, &written, &size, &type, name.data());
    GLint location{glGetUniformLocation(handle, name.data())};
    uniformLocations[name] = location;
  }
}

void GLSLProgram::use() {
  if (handle <= 0 || !linked)
    throw GLSLProgramException{"Shader has not been linked"};

  glUseProgram(handle);
}

int GLSLProgram::getHandle() { return handle; }

bool GLSLProgram::isLinked() { return linked; }

void GLSLProgram::setUniform(const std::string &name, float x, float y,
                             float z) {
  GLint loc{getUniformLocation(name)};
  glUniform3f(loc, x, y, z);
}

void GLSLProgram::setUniform(const std::string &name, const glm::vec2 &v) {
  GLint loc{getUniformLocation(name)};
  glUniform2f(loc, v.x, v.y);
}

void GLSLProgram::setUniform(const std::string &name, const glm::vec3 &v) {
  this->setUniform(name, v.x, v.y, v.z);
}

void GLSLProgram::setUniform(const std::string &name, const glm::vec4 &v) {
  GLint loc{getUniformLocation(name)};
  glUniform4f(loc, v.x, v.y, v.z, v.w);
}

void GLSLProgram::setUniform(const std::string &name, const glm::mat3 &m) {
  GLint loc{getUniformLocation(name)};
  glUniformMatrix3fv(loc, 1, GL_FALSE, &m[0][0]);
}

void GLSLProgram::setUniform(const std::string &name, const glm::mat4 &m) {
  GLint loc{getUniformLocation(name)};
  glUniformMatrix4fv(loc, 1, GL_FALSE, &m[0][0]);
}

void GLSLProgram::setUniform(const std::string &name, int val) {
  GLint loc{getUniformLocation(name)};
  glUniform1i(loc, val);
}

void GLSLProgram::setUniform(const std::string &name, bool val) {
  GLint loc{getUniformLocation(name)};
  glUniform1i(loc, val);
}

void GLSLProgram::setUniform(const std::string &name, float val) {
  GLint loc{getUniformLocation(name)};
  glUniform1f(loc, val);
}

void GLSLProgram::setUniform(const std::string &name, GLuint val) {
  GLint loc{getUniformLocation(name)};
  glUniform1ui(loc, val);
}
void GLSLProgram::setCameraUniforms(const glm::mat4 &projectionMatrix,
                                    const glm::mat4 &viewMatrix) {
  setUniform("ProjectionMatrix", projectionMatrix);
  setUniform("ViewMatrix", viewMatrix);
}

void GLSLProgram::setObjectUniforms(const glm::mat4 &projectionMatrix,
                                    const glm::mat4 &viewMatrix,
                                    const glm::mat4 &modelMatrix) {
  glm::mat4 mv{viewMatrix * modelMatrix};
  glm::mat3 normalMatrix{glm::transpose(glm::inverse(glm::mat3(mv)))};
  setUniform("NormalMatrix", normalMatrix);
  setUniform("MVP", projectionMatrix * viewMatrix * modelMatrix);
  setUniform("ModelViewMatrix", viewMatrix * modelMatrix);
  setUniform("ModelMatrix", modelMatrix);
}

void GLSLProgram::setLightUniforms(const glm::mat4 &view) {
  setUniform("Light.Position", view * glm::vec4{SceneLights::pLight.pos, 1.0f});
  setUniform("PointNear", SceneLights::pointNear);
  setUniform("PointFar", SceneLights::pointFar);

  setUniform("InvViewMatrix", glm::inverse(view));

  glm::mat4 bias{glm::translate(glm::mat4{1.0f}, glm::vec3{0.5f}) *
                 glm::scale(glm::mat4{1.0f}, glm::vec3{0.5f})};
  setUniform("Spot.Position", view * glm::vec4{SceneLights::spLight.pos, 1.0f});
  setUniform("Spot.Direction",
             glm::mat3(view) * glm::normalize(SceneLights::spLight.target -
                                              SceneLights::spLight.pos));
  setUniform("SpotShadowMatrix",
             bias * SceneLights::spotViewProj() * glm::inverse(view));
}
void GLSLProgram::setLightConstants() {
  using namespace SceneLights;

  setUniform("Light.La", pLight.properties.La);
  setUniform("Light.Ld", pLight.properties.Ld);
  setUniform("Light.Ls", pLight.properties.Ls);

  setUniform("Spot.La", spLight.properties.La);
  setUniform("Spot.Ld", spLight.properties.Ld);
  setUniform("Spot.Ls", spLight.properties.Ls);
  setUniform("Spot.Exponent", spLight.exponent);
  setUniform("Spot.Cutoff", spLight.cutoff);
}

void GLSLProgram::setShadowUniforms(const glm::mat4 &lightVP,
                                    const glm::mat4 &model) {
  setUniform("LightMVP", lightVP * model);
}

int GLSLProgram::getUniformLocation(const std::string &name) {
  auto pos{uniformLocations.find(name)};

  if (pos == uniformLocations.end()) {
    GLint loc{glGetUniformLocation(handle, name.data())};
    uniformLocations[name] = loc;
    return loc;
  }

  return pos->second;
}

void GLSLProgram::validate() {
  if (!linked)
    throw GLSLProgramException{"Program is not linked"};
  GLint status;
  glValidateProgram(handle);
  glGetProgramiv(handle, GL_VALIDATE_STATUS, &status);

  if (status == GL_FALSE) {
    int len{};

    glGetProgramiv(handle, GL_INFO_LOG_LENGTH, &len);
    if (len > 0) {
      std::string log(len, ' ');
      glGetProgramInfoLog(handle, len, nullptr, log.data());

      throw GLSLProgramException{
          std::string("Program failed to validate\n" + log)};
    }
  }
}

bool GLSLProgram::fileExists(const std::string &fileName) {
  return std::filesystem::exists(fileName);
}
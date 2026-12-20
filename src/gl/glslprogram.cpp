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

GLSLProgram::GLSLProgram(std::initializer_list<const char *> files,
                         std::initializer_list<const char *> feedbackVaryings) {
  for (const char *f : files)
    compileShader(f);
  if (feedbackVaryings.size() > 0)
    setFeedbackVaryings(feedbackVaryings);
  link();
}

GLSLProgram::~GLSLProgram() {
  if (m_handle == 0)
    return;
  detachAndDeleteShaderObjects();
  // Delete the program
  glDeleteProgram(m_handle);
}

void GLSLProgram::detachAndDeleteShaderObjects() {
  // Detach and delete the shader objects (if they're not already removed)
  GLint numShaders{0};
  glGetProgramiv(m_handle, GL_ATTACHED_SHADERS, &numShaders);
  std::vector<GLuint> shaders(numShaders);
  glGetAttachedShaders(m_handle, numShaders, nullptr, shaders.data());
  for (const auto shader : shaders) {
    glDetachShader(m_handle, shader);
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

  if (m_handle <= 0) {
    m_handle = glCreateProgram();
    if (m_handle == 0) {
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
    glAttachShader(m_handle, shader);
  }
}

void GLSLProgram::link() {
  if (m_linked)
    return;
  if (m_handle <= 0)
    throw GLSLProgramException{"Program has not been compiled."};

  glLinkProgram(m_handle);

  GLint status;
  std::string msg{};
  glGetProgramiv(m_handle, GL_LINK_STATUS, &status);
  if (status == GL_FALSE) {
    msg += "Program linking failed!\n";

    // Get and print the info log
    GLint logLen;
    glGetProgramiv(m_handle, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetProgramInfoLog(m_handle, logLen, &written, log.data());
      msg += log;
    }
  } else {
    findUniformLocations();
    m_linked = true;
  }

  detachAndDeleteShaderObjects();

  if (status == GL_FALSE)
    throw GLSLProgramException{msg};
}

void GLSLProgram::findUniformLocations() {
  m_uniformLocations.clear();

  GLint numOfUniforms{0};
  GLint maxLen;

  glGetProgramiv(m_handle, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLen);
  glGetProgramiv(m_handle, GL_ACTIVE_UNIFORMS, &numOfUniforms);

  std::string name(maxLen, ' ');
  for (int i{}; i < numOfUniforms; i++) {
    GLint size;
    GLenum type;
    GLsizei written;

    glGetActiveUniform(m_handle, i, maxLen, &written, &size, &type,
                       name.data());
    GLint location{glGetUniformLocation(m_handle, name.data())};
    m_uniformLocations[name] = location;
  }
}

void GLSLProgram::use() {
  if (m_handle <= 0 || !m_linked)
    throw GLSLProgramException{"Shader has not been m_linked"};

  glUseProgram(m_handle);
}

int GLSLProgram::getHandle() { return m_handle; }

bool GLSLProgram::isLinked() { return m_linked; }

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
  using namespace SceneLights;

  for (std::size_t i{}; i < pLights.size(); i++)
    setUniform(std::format("PointLights[{}].Position", i),
               view * glm::vec4{pLights[i].pos, 1.0f});
  setUniform("Light.Position",
             view * glm::vec4{pLights[0].pos, 1.0f}); // legacy

  setUniform("PointNear", pointNear);
  setUniform("PointFar", pointFar);

  glm::mat4 invView{glm::inverse(view)};

  setUniform("InvViewMatrix", invView);

  spLight.pos = glm::vec3(invView[3]);
  spLight.pos.y -= 1.0f;
  spLight.target = spLight.pos - glm::vec3(invView[2]);
  glm::vec3 up = glm::vec3(invView[1]);

  glm::mat4 bias{glm::translate(glm::mat4{1.0f}, glm::vec3{0.5f}) *
                 glm::scale(glm::mat4{1.0f}, glm::vec3{0.5f})};
  setUniform("Spot.Position", view * glm::vec4{spLight.pos, 1.0f});
  setUniform("Spot.Direction",
             glm::mat3(view) * glm::normalize(spLight.target - spLight.pos));
  setUniform("Spot.Enabled", spLight.isEnabled);
  setUniform("SpotShadowMatrix", bias * spotViewProj(up) * glm::inverse(view));
}

void GLSLProgram::setLightConstants() {
  using namespace SceneLights;

  setUniform("NumPointLights", static_cast<int>(pLights.size()));
  setUniform("GlobalAmbient", globalAmbient);

  for (std::size_t i{}; i < pLights.size(); i++) {
    const auto p{std::format("PointLights[{}].", i)};
    setUniform(p + "La", pLights[i].properties.La);
    setUniform(p + "Ld", pLights[i].properties.Ld);
    setUniform(p + "Ls", pLights[i].properties.Ls);
    setUniform(p + "Atten", pLights[i].properties.atten);
  }

  // legacy single-light names, for the shaders not migrated yet
  setUniform("Light.La", pLights[0].properties.La);
  setUniform("Light.Ld", pLights[0].properties.Ld);
  setUniform("Light.Ls", pLights[0].properties.Ls);
  setUniform("Light.Atten", pLights[0].properties.atten);

  setUniform("Spot.La", spLight.properties.La);
  setUniform("Spot.Ld", spLight.properties.Ld);
  setUniform("Spot.Ls", spLight.properties.Ls);
  setUniform("Spot.Atten", spLight.properties.atten);
  setUniform("Spot.Exponent", spLight.exponent);
  setUniform("Spot.Cutoff", spLight.cutoff);
}

void GLSLProgram::setShadowUniforms(const glm::mat4 &lightVP,
                                    const glm::mat4 &model) {
  setUniform("LightMVP", lightVP * model);
}
void GLSLProgram::setFeedbackVaryings(const std::vector<const char *> &names) {
  glTransformFeedbackVaryings(m_handle, static_cast<GLsizei>(names.size()),
                              names.data(),
                              GL_SEPARATE_ATTRIBS); // Three separate buffers
}

int GLSLProgram::getUniformLocation(const std::string &name) {
  auto pos{m_uniformLocations.find(name)};

  if (pos == m_uniformLocations.end()) {
    GLint loc{glGetUniformLocation(m_handle, name.data())};
    m_uniformLocations[name] = loc;
    return loc;
  }

  return pos->second;
}

void GLSLProgram::validate() {
  if (!m_linked)
    throw GLSLProgramException{"Program is not m_linked"};
  GLint status;
  glValidateProgram(m_handle);
  glGetProgramiv(m_handle, GL_VALIDATE_STATUS, &status);

  if (status == GL_FALSE) {
    int len{};

    glGetProgramiv(m_handle, GL_INFO_LOG_LENGTH, &len);
    if (len > 0) {
      std::string log(len, ' ');
      glGetProgramInfoLog(m_handle, len, nullptr, log.data());

      throw GLSLProgramException{
          std::string("Program failed to validate\n" + log)};
    }
  }
}

bool GLSLProgram::fileExists(const std::string &fileName) {
  return std::filesystem::exists(fileName);
}
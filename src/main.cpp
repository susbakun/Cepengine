#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

std::string loadShaderAsString(const std::string &path) {
  std::ifstream fs{path};
  if (!fs.is_open()) {
    std::cerr << "Failed to open the file: " << path << "\n";
    exit(EXIT_FAILURE);
  }

  fs.seekg(0, std::ios::end);
  auto fileSize{fs.tellg()};
  fs.seekg(0, std::ios::beg);

  std::string shaderString(static_cast<std::size_t>(fileSize), '\0');

  if (!fs.read(shaderString.data(), fileSize)) {
    std::cerr << "Failed to read the file: " << path << "\n";
    exit(EXIT_FAILURE);
  };

  return shaderString;
}

void render_cube(GLuint &vaoHandle, GLuint &eboHandle) {
  // clang-format off
  float vertexData[] = {
    // x, y, z    r, g, b
    -0.8f, -0.8f, 0.0f, 1.0f, 0.0f, 0.0f,
    0.8f, -0.8f, 0.0f, 0.0f, 1.0f, 0.0f,
    -0.8f, 0.8f, 0.0f, 0.0f, 0.0f, 1.0f,
    0.8f, 0.8f, 0.0f, 1.0f, 0.0f, 1.0f,
  };

  unsigned int indices[] = {
    0, 1, 2,
    2, 1, 3
  };

  // clang-format on

  // Creating buffers
  glGenBuffers(1, &eboHandle);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboHandle);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * 6, indices,
               GL_STATIC_DRAW);

  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);

  // Populate the vertex buffer
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 24, vertexData, GL_STATIC_DRAW);

  // Create and setup vertex array object
  glGenVertexArrays(1, &vaoHandle);
  glBindVertexArray(vaoHandle);

  // Enable vertex attribute arrays
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);

  // Bind the vbo
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);

  // Map index 0 to the position buffer
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 6, nullptr);

  // Map index 1 to the color buffer
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 6,
                        (void *)(sizeof(float) * 3));

  // Unbind the vao
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void initUniformBlock(GLuint program) {
  GLuint blockIndex{glGetUniformBlockIndex(program, "BlobSettings")};

  GLint blockSize;
  glGetActiveUniformBlockiv(program, blockIndex, GL_UNIFORM_BLOCK_DATA_SIZE,
                            &blockSize);
  std::vector<std::byte> blockData(blockSize);
  const GLchar *names[] = {"BlobSettings.InnerColor", "BlobSettings.OuterColor",
                           "BlobSettings.RadiusInner",
                           "BlobSettings.RadiusOuter"};
  GLuint indices[4];
  glGetUniformIndices(program, 4, names, indices);

  GLint offsets[4];
  glGetActiveUniformsiv(program, 4, indices, GL_UNIFORM_OFFSET, offsets);

  // store the data in the buffer at the appropriate offset
  GLfloat innerColor[] = {1.0f, 1.0f, 0.75f, 1.0f};
  GLfloat outerColor[] = {0.0f, 0.0f, 0.0f, 0.0f};
  GLfloat innerRadius = 0.25f, outerRadius = 0.45f;

  std::memcpy(blockData.data() + offsets[0], innerColor, sizeof(innerColor));
  std::memcpy(blockData.data() + offsets[1], outerColor, sizeof(outerColor));
  std::memcpy(blockData.data() + offsets[2], &innerRadius, sizeof(innerRadius));
  std::memcpy(blockData.data() + offsets[3], &outerRadius, sizeof(outerRadius));

  GLuint uboHandle;
  glGenBuffers(1, &uboHandle);
  glBindBuffer(GL_UNIFORM_BUFFER, uboHandle);
  glBufferData(GL_UNIFORM_BUFFER, blockSize, blockData.data(), GL_DYNAMIC_DRAW);
  glUniformBlockBinding(program, blockIndex, 0);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, uboHandle);
}

void initVao(GLuint vaoHandle) {

  // clang-format off
  float vertexData[] = {
    // x, y, z      u, v
        -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,
         0.8f, -0.8f, 0.0f, 1.0f, 0.0f,
         0.8f,  0.8f, 0.0f, 1.0f, 1.0f,
         -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,
          0.8f, 0.8f, 0.0f, 1.0f, 1.0f,
          -0.8f, 0.8f, 0.0f, 0.0f, 1.0f
     };

  // clang-format on

  // Creating buffers
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);

  // Populate the vertex buffer
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ARRAY_BUFFER, 30 * sizeof(float), vertexData, GL_STATIC_DRAW);

  // Create and setup vertex array object
  glGenVertexArrays(1, &vaoHandle);
  glBindVertexArray(vaoHandle);

  // Enable vertex attribute arrays
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);

  // Bind the vbo
  glBindBuffer(GL_ARRAY_BUFFER, vboHandle);

  // Map index 0 to the position part
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 5, nullptr);

  // Map index 1 to the texture part
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 5,
                        (void *)(sizeof(float) * 3));

  // Unbind the vao
  glBindVertexArray(0);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

int main() {
  if (!glfwInit()) {
    std::cerr << "Unable to initialize GLFW!\n";
    return EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

  GLFWwindow *window = glfwCreateWindow(800, 600, "shd4", nullptr, nullptr);

  if (!window) {
    std::cerr << "Unable to create window!\n";
    glfwTerminate();
    return EXIT_FAILURE;
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
    std::cerr << "Unable to load OpenGL functions!\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_FAILURE;
  }

  // shaders
  GLuint vertShader{glCreateShader(GL_VERTEX_SHADER)};
  if (vertShader == 0) {
    std::cerr << "Error creating vertex shader." << "\n";
    exit(EXIT_FAILURE);
  }
  std::string vShaderCode{loadShaderAsString("shaders/basic.vert.glsl")};
  const GLchar *vCodeArray[]{vShaderCode.c_str()};
  glShaderSource(vertShader, 1, vCodeArray, nullptr);
  glCompileShader(vertShader);
  GLint result;
  glGetShaderiv(vertShader, GL_COMPILE_STATUS, &result);
  if (result == GL_FALSE) {
    std::cerr << "Vertex shader compilation failed!" << "\n";

    // Get and print the info log
    GLint logLen;
    glGetShaderiv(vertShader, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetShaderInfoLog(vertShader, logLen, &written, log.data());
      std::cerr << "Shader log: " << "\n" << log;
    }
  }

  GLuint fragShader{glCreateShader(GL_FRAGMENT_SHADER)};
  if (fragShader == 0) {
    std::cerr << "Error creating fragment shader." << "\n";
    exit(EXIT_FAILURE);
  }
  std::string fShaderCode{loadShaderAsString("shaders/basic.frag.glsl")};
  const GLchar *fCodeArray[]{fShaderCode.c_str()};
  glShaderSource(fragShader, 1, fCodeArray, nullptr);
  glCompileShader(fragShader);

  glGetShaderiv(fragShader, GL_COMPILE_STATUS, &result);
  if (result == GL_FALSE) {
    std::cerr << "Fragment shader compilation failed!" << "\n";

    // Get and print the info log
    GLint logLen;
    glGetShaderiv(fragShader, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetShaderInfoLog(fragShader, logLen, &written, log.data());
      std::cerr << "Shader log: " << "\n" << log;
    }
  }

  // program
  GLuint program{glCreateProgram()};
  if (program == 0) {
    std::cerr << "Error creating program." << "\n";
    exit(EXIT_FAILURE);
  }
  glAttachShader(program, vertShader);
  glAttachShader(program, fragShader);
  glLinkProgram(program);
  GLint status;
  glGetProgramiv(program, GL_LINK_STATUS, &status);
  if (status == GL_FALSE) {
    std::cerr << "Program linking failed!" << "\n";

    // Get and print the info log
    GLint logLen;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 0) {
      std::string log(logLen, ' ');
      GLsizei written;
      glGetProgramInfoLog(program, logLen, &written, log.data());
      std::cerr << "Shader log: " << "\n" << log;
    }
  } else {
    glUseProgram(program);
  }

  // Detach and delete shader objects
  glDetachShader(program, vertShader);
  glDetachShader(program, fragShader);
  glDeleteShader(vertShader);
  glDeleteShader(fragShader);

  GLuint vaoHandle;
  initUniformBlock(program);
  initVao(vaoHandle);

  while (!glfwWindowShouldClose(window)) {
    // draw first and then render
    glClear(GL_COLOR_BUFFER_BIT);

    glBindVertexArray(vaoHandle);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glfwSwapBuffers(window);
    glfwPollEvents();

    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  }

  glfwDestroyWindow(window);
  glfwTerminate();
  return EXIT_SUCCESS;
}
#include "particle_system.hpp"
#include "mesh_desc.hpp"
#include "mesh_helpers.hpp"
#include "model.hpp"
#include "particle_data.hpp"
#include <vector>

namespace {
void bindAttrib(GLuint loc, GLint comps, GLuint buf) {
  glBindBuffer(GL_ARRAY_BUFFER, buf);
  glVertexAttribPointer(loc, comps, GL_FLOAT, GL_FALSE, 0, nullptr);
  glEnableVertexAttribArray(loc);
}
} // namespace

ParticleSystem::ParticleSystem(const ParticleData &pData)
    : m_count{pData.count}, m_quad{getQuad(0.5f), getQuad(0.5f)} {

  std::vector<GLfloat> positions(pData.count * 3,
                                 0.0f); // everything starts at the emitter
  std::vector<GLfloat> ages(pData.count);
  const float rate{pData.lifetime / pData.count};
  for (int i{}; i < pData.count; i++) {
    ages[i] = rate * (i - pData.count); // negative: not born yet
  }

  std::vector<GLfloat> rotations(pData.count * 2, 0.0f);

  const GLsizeiptr v3Bytes{
      static_cast<GLsizeiptr>(sizeof(GLfloat) * pData.count * 3)};
  const GLsizeiptr v2Bytes{
      static_cast<GLsizeiptr>(sizeof(GLfloat) * pData.count * 2)};
  const GLsizeiptr v1Bytes{
      static_cast<GLsizeiptr>(sizeof(GLfloat) * pData.count)};

  glGenBuffers(2, m_pos.data());
  glGenBuffers(2, m_vel.data());
  glGenBuffers(2, m_age.data());
  glGenBuffers(2, m_rot.data());
  glGenBuffers(1, &m_initVel);

  auto alloc = [](GLuint buf, GLsizeiptr bytes, const void *src, GLenum usage) {
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    glBufferData(GL_ARRAY_BUFFER, bytes, src, usage);
  };
  // set A holds the initial state, set B is just allocated
  alloc(m_pos[0], v3Bytes, positions.data(), GL_DYNAMIC_COPY);
  alloc(m_pos[1], v3Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_vel[0], v3Bytes, pData.initVel.data(), GL_DYNAMIC_COPY);
  alloc(m_vel[1], v3Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_age[0], v1Bytes, ages.data(), GL_DYNAMIC_COPY);
  alloc(m_age[1], v1Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_rot[0], v2Bytes, rotations.data(), GL_DYNAMIC_COPY);
  alloc(m_rot[1], v2Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_initVel, v3Bytes, pData.initVel.data(),
        GL_STATIC_DRAW); // read-only copy

  // Update side: one VAO per buffer set, plain per-vertex attributes (divisor
  // 0)
  glGenVertexArrays(2, m_updateVao.data());
  for (int i{}; i < 2; i++) {
    glBindVertexArray(m_updateVao[i]);
    bindAttrib(0, 3, m_pos[i]);
    bindAttrib(1, 3, m_vel[i]);
    bindAttrib(2, 1, m_age[i]);
    bindAttrib(3, 2, m_rot[i]);
    bindAttrib(4, 3, m_initVel); // shared by both
  }

  // Feedback objects: where each pass writes its output
  glGenTransformFeedbacks(2, m_feedback.data());
  for (int i{}; i < 2; i++) {
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, m_feedback[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, m_pos[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 1, m_vel[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 2, m_age[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 3, m_rot[i]);
  }
  glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, 0);

  // Render side: the quad, with this set's position and age as per-instance
  // attributes
  for (int i{}; i < 2; i++) {
    m_quad[i].attachInstanceBuffer(4, 3, m_pos[i], 1);
    m_quad[i].attachInstanceBuffer(5, 1, m_age[i], 1);
    m_quad[i].attachInstanceBuffer(6, 2, m_rot[i], 1);
  }

  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void ParticleSystem::update() {
  const int write{1 - m_read};

  glEnable(GL_RASTERIZER_DISCARD); // no drawing, only capture
  glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, m_feedback[write]);
  glBeginTransformFeedback(GL_POINTS);
  glBindVertexArray(m_updateVao[m_read]);
  glDrawArrays(GL_POINTS, 0, m_count);
  glEndTransformFeedback();
  glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, 0);
  glBindVertexArray(0);
  glDisable(GL_RASTERIZER_DISCARD);

  m_read = write; // the new state becomes current
}

void ParticleSystem::render() const {
  m_quad[m_read].renderMeshInstanced(m_count);
}

void ParticleSystem::render(Model &model) const {
  model.attachInstanceBuffer(4, 3, m_pos[m_read], 1);
  model.attachInstanceBuffer(5, 1, m_age[m_read], 1);
  model.attachInstanceBuffer(6, 2, m_rot[m_read], 1);
  model.renderModelInstanced(m_count);
}

ParticleSystem::~ParticleSystem() {
  glDeleteBuffers(2, m_pos.data());
  glDeleteBuffers(2, m_vel.data());
  glDeleteBuffers(2, m_age.data());
  glDeleteBuffers(2, m_rot.data());
  glDeleteBuffers(1, &m_initVel);
  glDeleteVertexArrays(2, m_updateVao.data());
  glDeleteTransformFeedbacks(2, m_feedback.data());
}
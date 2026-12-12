#include "particle_system.hpp"
#include "mesh_desc.hpp"
#include "mesh_helpers.hpp"
#include "particle.hpp"
#include <vector>

namespace {
void bindAttrib(GLuint loc, GLint comps, GLuint buf) {
  glBindBuffer(GL_ARRAY_BUFFER, buf);
  glVertexAttribPointer(loc, comps, GL_FLOAT, GL_FALSE, 0, nullptr);
  glEnableVertexAttribArray(loc);
}
} // namespace

ParticleSystem::ParticleSystem(int count, float lifetime,
                               const glm::mat3 &emitterBasis)
    : m_count{count}, m_quad{getQuad(0.5f), getQuad(0.5f)} {
  const auto data{Particle::makeFountainData(count, lifetime, emitterBasis)};

  std::vector<GLfloat> positions(count * 3,
                                 0.0f); // everything starts at the emitter
  std::vector<GLfloat> ages(count);
  const float rate{lifetime / count};
  for (int i{}; i < count; i++) {
    ages[i] = rate * (i - count); // negative: not born yet
  }

  const GLsizeiptr v3Bytes{
      static_cast<GLsizeiptr>(sizeof(GLfloat) * count * 3)};
  const GLsizeiptr v1Bytes{static_cast<GLsizeiptr>(sizeof(GLfloat) * count)};

  glGenBuffers(2, m_pos.data());
  glGenBuffers(2, m_vel.data());
  glGenBuffers(2, m_age.data());
  glGenBuffers(1, &m_initVel);

  auto alloc = [](GLuint buf, GLsizeiptr bytes, const void *src, GLenum usage) {
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    glBufferData(GL_ARRAY_BUFFER, bytes, src, usage);
  };
  // set A holds the initial state, set B is just allocated
  alloc(m_pos[0], v3Bytes, positions.data(), GL_DYNAMIC_COPY);
  alloc(m_pos[1], v3Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_vel[0], v3Bytes, data.initVel.data(), GL_DYNAMIC_COPY);
  alloc(m_vel[1], v3Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_age[0], v1Bytes, ages.data(), GL_DYNAMIC_COPY);
  alloc(m_age[1], v1Bytes, nullptr, GL_DYNAMIC_COPY);
  alloc(m_initVel, v3Bytes, data.initVel.data(),
        GL_STATIC_DRAW); // read-only copy

  // Update side: one VAO per buffer set, plain per-vertex attributes (divisor
  // 0)
  glGenVertexArrays(2, m_updateVao.data());
  for (int i{}; i < 2; i++) {
    glBindVertexArray(m_updateVao[i]);
    bindAttrib(0, 3, m_pos[i]);
    bindAttrib(1, 3, m_vel[i]);
    bindAttrib(2, 1, m_age[i]);
    bindAttrib(3, 3, m_initVel); // shared by both
  }

  // Feedback objects: where each pass writes its output
  glGenTransformFeedbacks(2, m_feedback.data());
  for (int i{}; i < 2; i++) {
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, m_feedback[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, m_pos[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 1, m_vel[i]);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 2, m_age[i]);
  }
  glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, 0);

  // Render side: the quad, with this set's position and age as per-instance
  // attributes
  for (int i{}; i < 2; i++) {
    m_quad[i].attachInstanceBuffer(4, 3, m_pos[i], 1);
    m_quad[i].attachInstanceBuffer(5, 1, m_age[i], 1);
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

ParticleSystem::~ParticleSystem() {
  glDeleteBuffers(2, m_pos.data());
  glDeleteBuffers(2, m_vel.data());
  glDeleteBuffers(2, m_age.data());
  glDeleteBuffers(1, &m_initVel);
  glDeleteVertexArrays(2, m_updateVao.data());
  glDeleteTransformFeedbacks(2, m_feedback.data());
}
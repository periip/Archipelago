#include "core/common.hpp"
#include "json/common.hpp"
#include "systems/render_system.hpp"

// VBO/IBO Setup
template <class T>
void RenderSystem::gl_bind_buffer(GLuint buffer_type,
                                  const std::vector<T>& buffer,
                                  GLuint* buffer_id) {
    glGenBuffers(1, buffer_id);
    glBindBuffer(buffer_type, *buffer_id);
    glBufferData(buffer_type, sizeof(buffer[0]) * buffer.size(), buffer.data(),
                 GL_STATIC_DRAW); // Data won't change (optimized for static geometry)
    gl_has_errors();
}

// Loads vertex data from config file
template <class T>
void RenderSystem::gl_initialize_vertices(const std::string& type,
                                          std::vector<T>& vbo,
                                          std::vector<uint16_t>& ibo,
                                          GLuint* vbo_id, GLuint* ibo_id) {
    vbo = config.get<std::vector<T>>("opengl", type, "vbo"); // Uploads vertex data to GPU
    ibo = config.get<std::vector<uint16_t>>("opengl", type, "ibo"); // Defines triangle indices
    gl_bind_buffer(GL_ARRAY_BUFFER, vbo, vbo_id);
    gl_bind_buffer(GL_ELEMENT_ARRAY_BUFFER, ibo, ibo_id);
    gl_has_errors();
    logger.info(format("Successfully binded %s VBO and IBO", type.c_str()));
}

void RenderSystem::gl_initialize_all_vertices() {
    // Creates two sets: sprite and screen
    gl_initialize_vertices("sprite", sprite_vbo, sprite_ibo, &sprite_vbo_id,
                           &sprite_ibo_id);
    gl_initialize_vertices("screen", screen_vbo, screen_ibo, &screen_vbo_id,
                           &screen_ibo_id);
}

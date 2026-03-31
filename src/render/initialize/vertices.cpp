#include "render/vertices.hpp"

#include "core/common.hpp"
#include "core/glad.hpp"
#include "json/common.hpp"
#include "systems/render_system.hpp"

// VBO/IBO Setup
template <class T>
void RenderSystem::gl_bind_buffer(GLuint buffer_type, const std::vector<T>& buffer, GLuint* buffer_id) {
    glGenBuffers(1, buffer_id);
    glBindBuffer(buffer_type, *buffer_id);
    glBufferData(buffer_type, sizeof(buffer[0]) * buffer.size(), buffer.data(),
                 GL_STATIC_DRAW);  // Data won't change (optimized for static geometry)
    gl_has_errors();
}

// Loads vertex data from config file
template <class T>
void RenderSystem::gl_initialize_vertices(const std::string& type, std::vector<T>& vbo, std::vector<uint16_t>& ibo,
                                          GLuint* vbo_id, GLuint* ibo_id) {
    vbo = config.get<std::vector<T>>("opengl", type, "vbo");         // Uploads vertex data to GPU
    ibo = config.get<std::vector<uint16_t>>("opengl", type, "ibo");  // Defines triangle indices
    gl_bind_buffer(GL_ARRAY_BUFFER, vbo, vbo_id);
    gl_bind_buffer(GL_ELEMENT_ARRAY_BUFFER, ibo, ibo_id);
    gl_has_errors();
    logger.info("Successfully binded %s VBO and IBO", type);
}

void RenderSystem::gl_initialize_all_vertices() {
    // Creates four sets: sprite, screen, tile and character
    gl_initialize_vertices("sprite", sprite_vbo, sprite_ibo, &sprite_vbo_id, &sprite_ibo_id);
    gl_initialize_vertices("screen", screen_vbo, screen_ibo, &screen_vbo_id, &screen_ibo_id);
    gl_initialize_vertices("tile", tile_vbo, tile_ibo, &tile_vbo_id, &tile_ibo_id);

    // Setup text VAO and VBO for rendering text
    glGenVertexArrays(1, &text_vao);
    glBindVertexArray(text_vao);
    gl_bind_buffer(GL_ARRAY_BUFFER, config.get<std::vector<TextVertex>>("opengl", "text", "vbo"), &text_vbo_id);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex),
                          reinterpret_cast<void*>(offsetof(TextVertex, tex_coord)));

    glBindVertexArray(vao);
    gl_has_errors();
}

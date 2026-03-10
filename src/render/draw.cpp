#include "core/glad.hpp"
#include "systems/render_system.hpp"

// Render Single Sprite (Core Drawing Function):
void RenderSystem::render_sprite(const Sprite& sprite, const mat4& model_matrix, const mat4& view_matrix,
                                 const mat4& projection_matrix, const vec4& color, const bool shape_only) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 4. Bind texture to shader
    bind_texture(program, "sampleTexture", sprite.texture.get_id(), 0);

    // 5. Bind uniforms (specifically modelMatrix) to shader
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", sprite.texture.get_size());
    bind_uniform(program, "worldSize", sprite.texture.get_size());
    bind_uniform(program, "anchor", sprite.anchor);
    bind_uniform(program, "spriteColor", color);
    bind_uniform(program, "imageSize", sprite.texture.get_tex_size());
    bind_uniform(program, "subspacePosition", sprite.texture.get_img_loc());
    bind_uniform(program, "textureSize", sprite.texture.get_img_size());
    bind_uniform(program, "shapeOnly", shape_only);
    bind_uniform(program, "margin", sprite.texture.get_margin());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

void RenderSystem::render_outline(const Sprite& sprite, const mat4& model_matrix, const mat4& view_matrix,
                                  const mat4& projection_matrix, const Outline& outline) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("outline");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 4. Bind texture to shader
    bind_texture(program, "sampleTexture", sprite.texture.get_id(), 0);

    // 5. Bind uniforms (specifically modelMatrix) to shader
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", sprite.texture.get_size());
    bind_uniform(program, "worldSize", sprite.texture.get_size());
    bind_uniform(program, "anchor", sprite.anchor);
    bind_uniform(program, "outlineColor", outline.color);
    bind_uniform(program, "outlineSize", outline.size);
    bind_uniform(program, "screenResolution", vec2(width, height));
    bind_uniform(program, "imageSize", sprite.texture.get_tex_size());
    bind_uniform(program, "subspacePosition", sprite.texture.get_img_loc());
    bind_uniform(program, "textureSize", sprite.texture.get_img_size());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

bool RenderSystem::distance_check(const mat4& model_matrix) {
    const vec2 player_position = g_player.transform().position;
    const vec2 object_position = vec2(model_matrix[3]);
    const float distance_2 = glm::length2(player_position - object_position);
    // Should based on the fov of the player
    const float max_distance_2 = 256.f * 256.f;
    return distance_2 <= max_distance_2;
}

void RenderSystem::render_debug_mesh(const TriangleMesh& mesh, const mat4& view_matrix, const mat4& projection_matrix,
                                     const vec4& color) {
    auto program = shaders.at("debug_mesh");
    glUseProgram(program);

    std::vector<vec2> vertices;
    for (const auto& triangle : mesh.trigs) {
        for (const auto& point : triangle.points) {
            vertices.push_back(point);
        }
    }

    if (vertices.empty()) {
        return;
    }

    GLuint debug_vbo;
    glGenBuffers(1, &debug_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, debug_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(vec2), vertices.data(), GL_STREAM_DRAW);  // NOLINT

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(vec2), 0);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "debugColor", color);

    for (size_t i = 0; i < mesh.trigs.size(); ++i) {
        glDrawArrays(GL_LINE_LOOP, static_cast<int>(i) * 3, 3);
    }
    // glDrawArrays(GL_LINE_LOOP, 0, static_cast<int>(vertices.size()));

    glDeleteBuffers(1, &debug_vbo);
    gl_has_errors();
}

void RenderSystem::render_text(const Text& text, const mat4& model_matrix, const mat4& view_matrix,
                               const mat4& projection_matrix, const vec4& color) {
    auto program = shaders.at("text");
    glUseProgram(program);
    glBindVertexArray(text_vao);

    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "textColor", color);

    // 2D cumulative offset in local space
    vec2 cum_offset(0, 0);

    for (const auto c : text.data) {
        const auto ch = fonts[text.font_name][c];
        cum_offset += vec2(static_cast<float>(ch.bearing.x), -static_cast<float>(ch.size.y - ch.bearing.y));

        const auto w = static_cast<float>(ch.size.x);
        const auto h = static_cast<float>(ch.size.y);
        bind_uniform(program, "offset", cum_offset);
        bind_uniform(program, "size", ch.size);
        bind_texture(program, "text", ch.texture_id, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        cum_offset.x += static_cast<float>(ch.advance >> 6);
    }

    glBindVertexArray(vao);
}

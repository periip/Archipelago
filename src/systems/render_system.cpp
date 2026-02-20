#include "systems/render_system.hpp"

#include <ft2build.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include FT_FREETYPE_H

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"  // Subscribe to key events
#include "core/format.hpp"
#include "core/glad.hpp"
#include "core/image.hpp"
#include "core/player.hpp"
#include "core/utilities.hpp"
#include "json/common.hpp"
#include "systems/world_system.hpp"
#include "systems/world_time/world_time_system.hpp"
#include "tween/keyframe.hpp"

// Cleans up GLFW when RenderSystem is destroyed
RenderSystem::~RenderSystem() {
    glfwDestroyWindow(window);
}

void RenderSystem::initialize(Config a_config) {
    logger = Logger("RenderSystem", LoggerCategory::System);
    config = std::move(a_config);
    gl_initialize();

    // Initialize the user interface
    ui.initialize(window);

    const int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);
    test();

    logger.info("Successfully initialized RenderSystem with priority %d", a_priority);
}

// Used by shaders to transform vertices
mat4 RenderSystem::to_model_matrix(const Transform& transform) {
    mat4 model = mat4(1.f);
    model = translate(model, transform.position);
    model = rotate(model, radians(transform.rotation.z), vec3(0.f, 0.f, 1.f));
    model = scale(model, vec3(transform.scale, 1.f));
    return model;
}

// Render Single Sprite (Core Drawing Function):
void RenderSystem::render_sprite(const Texture& texture, const Transform& transform, const mat4& view_matrix,
                                 const mat4& projection_matrix, const Keyframe& keyframe) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    const GLint position_loc = glGetAttribLocation(program, "inPosition");
    assert(position_loc >= 0);
    glEnableVertexAttribArray(static_cast<GLuint>(position_loc));
    glVertexAttribPointer(static_cast<GLuint>(position_loc), 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), nullptr);
    gl_has_errors();
    const GLint texcoord_loc = glGetAttribLocation(program, "inTexCoord");
    assert(texcoord_loc >= 0);
    glEnableVertexAttribArray(static_cast<GLuint>(texcoord_loc));
    glVertexAttribPointer(static_cast<GLuint>(texcoord_loc), 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                          reinterpret_cast<void*>(offsetof(SpriteVertex, tex_coord)));
    gl_has_errors();

    // 4. Bind texture to shader
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.get_id());
    gl_has_errors();

    // 5. Bind uniforms (specifically modelMatrix) to shader
    auto model_matrix = to_model_matrix(transform);
    auto model_matrix_loc = glGetUniformLocation(program, "modelMatrix");
    glUniformMatrix4fv(model_matrix_loc, 1, GL_FALSE, reinterpret_cast<float*>(&model_matrix));

    auto view_matrix_loc = glGetUniformLocation(program, "viewMatrix");
    glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, reinterpret_cast<const float*>(&view_matrix));

    auto projection_matrix_loc = glGetUniformLocation(program, "projectionMatrix");
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE, reinterpret_cast<const float*>(&projection_matrix));

    // Passes texture dimensions to shader
    auto texture_size_loc = glGetUniformLocation(program, "sampleTextureSize");
    glUniform2f(texture_size_loc, texture.get_width(), texture.get_height());

    auto sprite_color_loc = glGetUniformLocation(program, "spriteColor");
    glUniform4fv(sprite_color_loc, 1, value_ptr(keyframe.color));

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Render all layers
void RenderSystem::render() {
    auto view_matrix = g_player.get_view_matrix();                          // Camera transform
    auto projection_matrix = g_player.get_projection_matrix(aspect_ratio);  // Orthographic (2D, no perspective)

    // Render static objects from scene
    auto layers = scenes.at("test_scene").get<std::vector<std::vector<SceneObject>>>("layers");
    if (layers.size() > static_cast<size_t>(max_layers)) {
        logger.fatal("Number of layers is larger than maximum layers, quitting");
        assert(false);
    }

    for (size_t i = 0; i < layers.size(); i++) {
        // logger.debug(format("Rendering layer %d...", i));
        // glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        // Binds layer i's framebuffer (render to texture, not screen)
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[i]);
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,
                    GL_ONE_MINUS_SRC_ALPHA);  // Alpha blending: Allows transparency

        auto& scene_objects = layers[i];
        // Renders each scene object in this layer
        for (const auto& scene_object : scene_objects) {
            render_sprite(textures.at(scene_object.sprite_name), scene_object.transform, view_matrix,
                          projection_matrix);
        }
    }

    // Let's render all things to layer 1 for now (switches to the "Objects"
    // layer)
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[static_cast<int>(LayerType::Objects)].first);
    glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[static_cast<int>(LayerType::Objects)]);

    glEnable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    auto& entities = registry.textures.entities;
    auto& components = registry.textures.components;
    for (size_t i = 0; i < registry.textures.size(); i++) {  // Loop through all entities with Texture components
        auto& entity = entities[i];
        auto& texture = components[i];
        if (!registry.motions.has(entity)) {
            logger.error("Entity %d does not have motion data, cannot be rendered", entity.id());
            continue;
        }
        // Motion -> Transform -> renders sprite
        auto& motion = registry.motions.get(entity);
        Transform transform(vec3(motion.position, -motion.position.y), motion.scale, vec3(0.f, 0.f, motion.angle));
        if (registry.tweens.has(entity)) {
            auto& tween = registry.tweens.get(entity);
            transform.position += tween.curr_state.position;
            transform.scale *= tween.curr_state.scale;
            transform.rotation += tween.curr_state.rotation;
            render_sprite(texture, transform, view_matrix, projection_matrix, tween.curr_state);
        } else {
            render_sprite(texture, transform, view_matrix, projection_matrix);
        }
    }
}

void RenderSystem::post_processing() {
    for (int i = 0; i < 2; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers.back().first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers.back());
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,
                    GL_ONE_MINUS_SRC_ALPHA);  // Alpha blending: Allows transparency
        auto program = shaders.at("daynight");
        glUseProgram(program);
        glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
        const GLint in_position_loc = glGetAttribLocation(program, "inPosition");
        assert(in_position_loc >= 0);
        glEnableVertexAttribArray(in_position_loc);
        glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), nullptr);
        const GLint time_loc = glGetUniformLocation(program, "timePercentage");
        glUniform1f(time_loc, WorldTimeSystem::get_instance()->get_time_percentage());
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
        gl_has_errors();
        glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();

        std::swap(frame_buffers[i], frame_buffers.back());
    }
    return;
}

// Composite Layers to Screen
void RenderSystem::draw() {
    auto layers = scenes.at("test_scene").get<std::vector<std::vector<SceneObject>>>("layers");
    // Bind frame buffer to default screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, width, height);
    glClearColor(1.f, 1.f, 1.f, 1.f);  // Clears screen to white
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    glActiveTexture(GL_TEXTURE0);
    // Uses "screen" shader and fullscreen triangle geometry
    auto program = shaders.at("screen");
    glUseProgram(program);
    const GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    assert(in_position_loc >= 0);
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), nullptr);

    gl_has_errors();
    for (size_t i = 0; i < layers.size(); i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
        gl_has_errors();
        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();
    }
}

// Called every frame
void RenderSystem::step(float /*dt*/) {
    render();                 // Render all layers to framebuffers
    post_processing();        // Perform post-processing to any framebuffers
    draw();                   // Composite layers to screen
    ui.render();              // UI on top of everything
    renderText();

    glfwSwapBuffers(window);  // Present the final image to display
}

/// Holds all state information relevant to a character as loaded using FreeType
struct Character {
    unsigned int TextureID;  // ID handle of the glyph texture
    glm::ivec2 Size;         // Size of glyph
    glm::ivec2 Bearing;      // Offset from baseline to left/top of glyph
    unsigned int Advance;    // Horizontal offset to advance to next glyph
};

std::map<GLchar, Character> Characters;

void RenderSystem::test() {
    // FreeType
    // --------
    FT_Library ft;
    // All functions return a value different than 0 whenever an error occurred
    if (FT_Init_FreeType(&ft)) {
        logger.error("FREETYPE: Could not init FreeType Library");
        return;
    }

    // find path to font
    std::string font_name = font_path("Antonio-Bold.ttf");
    if (font_name.empty()) {
        logger.error("FREETYPE: Failed to load font_name");
        return;
    }

    FT_Face face;
    if (FT_New_Face(ft, font_name.c_str(), 0, &face)) {
        logger.error("FREETYPE: Failed to load font_name");
        return;
    } else {
        // set size to load glyphs as
        FT_Set_Pixel_Sizes(face, 0, 48);

        // disable byte-alignment restriction
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // load first 128 characters of ASCII set
        for (unsigned char c = 0; c < 128; c++) {
            // Load character glyph
            if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
                logger.error("FREETYTPE: Failed to load Glyph");
                continue;
            }
            // generate texture
            unsigned int texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, face->glyph->bitmap.width, face->glyph->bitmap.rows, 0, GL_RED,
                         GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);
            // set texture options
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            // now store character for later use
            Character character = {texture, glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
                                   glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                                   static_cast<unsigned int>(face->glyph->advance.x)};
            Characters.insert(std::pair<char, Character>(c, character));
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // glBindVertexArray(0);
}

void RenderSystem::renderText() {
    // configure VAO/VBO for texture quads
    // glGenVertexArrays(1, &text_vao);
    glGenBuffers(1, &text_vbo);

    // glBindVertexArray(text_vao);
    glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);  // inPosition
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);  // inTexCoord
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    vec3 color = vec3(0, 0, 1);
    float scale = 2.0f;
    float x = 500.0f;
    float y = 500.0f;
    std::string text = "TESTEEEEE";

    auto program = shaders.at("text");
    glUseProgram(program);

    const GLint projection_matrix_loc = glGetUniformLocation(program, "projection");
    glm::mat4 projection_matrix = glm::ortho(0.0f, (float)900, 0.0f, (float)600);
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE, reinterpret_cast<const float*>(&projection_matrix));

    const GLint color_loc = glGetUniformLocation(program, "textColor");
    glUniform3f(color_loc, color.x, color.y, color.z);

    // const GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    // assert(in_position_loc >= 0);
    // glEnableVertexAttribArray(in_position_loc);
    // glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE, sizeof(CharacterVertex), nullptr);

    // const GLint texcoord_loc = glGetAttribLocation(program, "inTexCoord");
    // assert(texcoord_loc >= 0);
    // glEnableVertexAttribArray(static_cast<GLuint>(texcoord_loc));
    // glVertexAttribPointer(static_cast<GLuint>(texcoord_loc), 2, GL_FLOAT, GL_FALSE, sizeof(CharacterVertex),
    //                       reinterpret_cast<void*>(offsetof(CharacterVertex, tex_coord)));

    glActiveTexture(GL_TEXTURE0);
    // glBindVertexArray(vao);

    // iterate through all characters
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++) {
        Character ch = Characters[*c];

        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;

        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;
        // update VBO for each character
        float vertices[6][4] = {
            {xpos, ypos + h, 0.0f, 0.0f}, {xpos, ypos, 0.0f, 1.0f},     {xpos + w, ypos, 1.0f, 1.0f},

            {xpos, ypos + h, 0.0f, 0.0f}, {xpos + w, ypos, 1.0f, 1.0f}, {xpos + w, ypos + h, 1.0f, 0.0f}};
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        gl_has_errors();
        // update content of VBO memory

        glBindBuffer(GL_ARRAY_BUFFER, text_vbo);

        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices),
                        vertices);  // be sure to use glBufferSubData and not glBufferData

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        // render quad

        glDrawArrays(GL_TRIANGLES, 0, 6);
        // now advance cursors for next glyph (note that advance is number of 1/64 pixels)
        x += (ch.Advance >> 6) * scale;  // bitshift by 6 to get value in pixels (2^6 = 64 (divide amount of 1/64th
                                         // pixels by 64 to get amount of pixels))
    }
    // glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}

Texture& RenderSystem::query_texture(const std::string& sprite_name) {
    if (textures.find(sprite_name) == textures.end()) {
        logger.error("Texture name '%s' cannot be found", sprite_name);
        return textures.at("error");
    }
    return textures.at(sprite_name);
}

GLuint RenderSystem::pre_render_map(const Texture& map) {
    const int map_width = static_cast<int>(map.get_width()), map_height = static_cast<int>(map.get_height());
    // Make use of the backup frame buffer for rendering textures to map
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers.back().first);

    // Bind the frame buffer to our own rendered texture
    GLuint world_texture_id;
    glGenTextures(1, &world_texture_id);
    glBindTexture(GL_TEXTURE_2D, world_texture_id);
    // Set size equal to our map size
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, map_width, map_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // Bind the texture to the frame buffer to render to our own target
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, world_texture_id, 0);
    gl_has_errors();

    // Render with map shader
    // Initialize our frame buffer
    glViewport(0, 0, map_width, map_height);
    glClearColor(1.f, 1.f, 1.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Reuse the screen vertices
    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    auto program = shaders.at("map");
    glUseProgram(program);

    // Bind vertices
    const GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), nullptr);

    // Bind uniforms
    const GLint grass_color_loc = glGetUniformLocation(program, "grassTileColor");
    assert(grass_color_loc >= 0);
    glUniform3fv(grass_color_loc, 1, value_ptr(tile_list[static_cast<int>(TileType::GRASS)].color / 255.f));
    const GLint map_loc = glGetUniformLocation(program, "mapTexture");
    const GLint grass_block_loc = glGetUniformLocation(program, "grassTexture");
    glUniform1i(map_loc, 0);
    glUniform1i(grass_block_loc, 1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, map.get_id());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, query_texture("grass_block_top").get_id());
    gl_has_errors();

    // Render textured map
    glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);

    // Restore the frame buffer texture to the original one
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, frame_buffers.back().second, 0);

    // For now, let's set the "island.png" texture to the new texture
    textures["island"].set_id(world_texture_id);
    return world_texture_id;
}

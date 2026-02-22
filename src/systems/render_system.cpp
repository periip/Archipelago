#include "systems/render_system.hpp"

#include <ft2build.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include FT_FREETYPE_H

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/glad.hpp"
#include "core/player.hpp"
#include "json/common.hpp"
#include "render/vertices.hpp"
#include "systems/time_system.hpp"
#include "systems/world_system.hpp"

// Cleans up GLFW when RenderSystem is destroyed
RenderSystem::~RenderSystem() {
    glfwDestroyWindow(window);
}

void RenderSystem::initialize(Config a_config) {
    config = std::move(a_config);
    key_listener_id = -1;
    toggle_fps = false;
    time_passed = 0;
    frames = 0;
    fps = 0;

    gl_initialize();

    // Initialize the user interface
    ui.initialize(window);

    // Initialize fonts
    font_renderer.initialize();

    const int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);

    key_listener_id = on_key_pressed.listen(this, &RenderSystem::on_key);

    logger.info("Successfully initialized RenderSystem with priority %d", a_priority);
}

void RenderSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_RELEASE) {
        return;
    }

    switch (key) {
        case GLFW_KEY_F:
            toggle_fps = !toggle_fps;
            break;
        default:
            break;
    }
}

void RenderSystem::render_fps(float dt) {
    const vec3 color = vec3(1, 1, 1);  // probably should make color constants
    const float scale = 1.0f;
    const float x = static_cast<float>(get_window_width()) - 175;
    const float y = static_cast<float>(get_window_height()) - 75;

    font_renderer.render_text("FPS: " + std::to_string(fps), x, y, scale, white);
    font_renderer.render_text("Frame time: " + std::to_string(static_cast<int>(frame_time)) + "ms", x, y - 60, scale,
                              white);
    font_renderer.render_text("1% low FPS: " + std::to_string(static_cast<int>(one_percent_low)), x, y - 120, scale,
                              white);
}

void RenderSystem::calculate_fps(float dt) {
    const int UPDATE_RATE = 250;
    time_passed += dt;
    frames++;

    if (fps == -1) {
        fps = static_cast<int>(1000 / time_passed);
        frame_time = dt;
        one_percent_low = static_cast<float>(fps);
    }

    frame_times.push_back(dt);
    if (time_passed >= UPDATE_RATE) {
        fps = static_cast<int>(frames * (1000 / time_passed));  // divide by 1000 since fps relative to one second

        frame_time = 0;
        for (const float t : frame_times) {
            frame_time += t;
        }
        frame_time /= static_cast<float>(frame_times.size());

        one_percent_low = 0;
        std::sort(frame_times.begin(), frame_times.end(), std::greater<float>());  // sort by slowest
        const int one_percent_idx =
            max(1, static_cast<int>(static_cast<float>(frame_times.size()) * 0.01f));  // index of lowest 1% frames
        for (int i = 0; i < one_percent_idx; i++) {
            one_percent_low += frame_times[i];
        }
        one_percent_low /= static_cast<float>(one_percent_idx);
        one_percent_low = 1000.0f / one_percent_low;  // convert to fps

        frame_times.clear();
        time_passed = 0;
        frames = 0;
    }

    font_renderer.render_text("FPS: " + std::to_string(fps), x, y, scale, color);
}

// Used by shaders to transform vertices
mat4 RenderSystem::to_model_matrix(const Transform& transform) {
    mat4 model = mat4(1.f);
    model = translate(model, vec3(transform.position, -transform.position.y));
    model = rotate(model, radians(transform.rotation), vec3(0.f, 0.f, 1.f));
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
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 4. Bind texture to shader
    bind_texture(program, "sampleTexture", texture.get_id(), 0);

    // 5. Bind uniforms (specifically modelMatrix) to shader
    auto model_matrix = to_model_matrix(transform);
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", texture.get_size());
    bind_uniform(program, "spriteColor", keyframe.color);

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
    registry.textures.for_each(
        [&](const Entity& entity, Texture& texture) {  // Loop through all entities with Texture components
            if (!registry.transforms.has(entity)) {
                logger.error("Entity %d does not have transform data, cannot be rendered", entity.id());
                return;
            }
            // Motion -> Transform -> renders sprite
            auto transform = registry.transforms.get(entity);
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                transform.position += tween.curr_state.transform.position;
                transform.scale *= tween.curr_state.transform.scale;
                transform.rotation += tween.curr_state.transform.rotation;
                render_sprite(texture, transform, view_matrix, projection_matrix, tween.curr_state);
            } else {
                render_sprite(texture, transform, view_matrix, projection_matrix);
            }
        });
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
        bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
        bind_uniform(program, "timePercentage", TimeSystem::get_instance()->get_time_percentage());
        bind_texture(program, "screenTexture", frame_buffers[i].second, 0);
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
    // Uses "screen" shader and fullscreen triangle geometry
    auto program = shaders.at("screen");
    glUseProgram(program);

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);

    for (size_t i = 0; i < layers.size(); i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        bind_texture(program, "screenTexture", frame_buffers[i].second, 0);
        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();
    }
}

// Called every frame
void RenderSystem::step(float dt) {
    render();                 // Render all layers to framebuffers
    post_processing();        // Perform post-processing to any framebuffers
    draw();                   // Composite layers to screen
    ui.render();              // UI on top of everything
    if (toggle_fps) {
        render_fps(dt);
    }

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
    // glBindVertexArray(0);
}

void RenderSystem::renderText() {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    vec3 color = vec3(0, 0, 1);
    float scale = 2.0f;
    float x = 200.0f;
    float y = 200.0f;
    std::string text = "TESTEEEEE";

    auto program = shaders.at("text");
    glUseProgram(program);

    const GLint projection_matrix_loc = glGetUniformLocation(program, "projection");
    glm::mat4 projection_matrix = glm::ortho(0.0f, (float)900, 0.0f, (float)600);
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE, reinterpret_cast<const float*>(&projection_matrix));

    const GLint color_loc = glGetUniformLocation(program, "textColor");
    glUniform3f(color_loc, color.x, color.y, color.z);

    glActiveTexture(GL_TEXTURE0);
    // glBindVertexArray(text_vao);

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
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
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

std::string RenderSystem::get_system_name() {
    return "RenderSystem";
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
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);

    // Bind uniforms
    bind_uniform(program, "grassTileColor", tile_list[static_cast<int>(TileType::GRASS)].color / 255.f);
    bind_texture(program, "mapTexture", map.get_id(), 0);
    bind_texture(program, "grassTexture", query_texture("grass_block_top").get_id(), 1);

    // Render textured map
    glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);

    // Restore the frame buffer texture to the original one
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, frame_buffers.back().second, 0);

    // For now, let's set the "island.png" texture to the new texture
    textures["island"].set_id(world_texture_id);
    return world_texture_id;
}

std::unordered_map<std::string, GLuint> RenderSystem::get_shaders() {
    return shaders;
}

int RenderSystem::get_window_width() {
    return width;
}

int RenderSystem::get_window_height() {
    return height;
}

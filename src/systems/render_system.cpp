// #include "systems/render_system.hpp"

#include "systems/render_system.hpp"

#include <map>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/glad.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"
#include "core/utilities.hpp"
#include "GLFW/glfw3.h"
#include "json/common.hpp"
#include "render/anchors.hpp"
#include "render/layers.hpp"
#include "render/ui/note_window.hpp"
#include "render/sprite_handler.hpp"
#include "render/ui/pause_screen.hpp"
#include "render/utilities.hpp"
#include "render/vertices.hpp"
#include "stb_image.h"
#include "systems/physics/physics_system.hpp"
#include "systems/time_system.hpp"

RenderSystem::RenderSystem() = default;

// Cleans up GLFW when RenderSystem is destroyed
RenderSystem::~RenderSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (resize_listener_id != -1) {
        on_resize.remove(resize_listener_id);
        resize_listener_id = -1;
    }
    glfwDestroyCursor(cursor);
    if (instance_vbo_id != 0) {
        glDeleteBuffers(1, &instance_vbo_id);
        instance_vbo_id = 0;
    }
    glfwDestroyWindow(window);
}

void RenderSystem::initialize(int a_priority) {
    config = Config(config_path("render.json"));
    logger = Logger("RenderSystem", LoggerCategory::Render);
    death_vignette_fade_duration_ms =
        max(1.f, config.get_optional<float>("death", "vignetteFadeDurationMs").value_or(1500.f));
    death_vignette_max_alpha = clamp(config.get_optional<float>("death", "vignetteMaxAlpha").value_or(0.85f), 0.f, 1.f);
    death_vignette_radius = clamp(config.get_optional<float>("death", "vignetteRadius").value_or(0.5f), 0.f, 1.f);
    death_vignette_softness = max(0.001f, config.get_optional<float>("death", "vignetteSoftness").value_or(0.45f));
    g_player.set_death_respawn_delay_ms(death_vignette_fade_duration_ms);
    key_listener_id = -1;
    resize_listener_id = -1;
    resize_pending = false;
    pending_width = 0;
    pending_height = 0;
    toggle_fps = false;
    time_passed = 0;
    fps = -1;
    frame_time = -1;
    one_percent_low = -1;

    gl_initialize();

    // Initialize fonts
    freetype_initialize();

    GameSystem::initialize(a_priority);
    key_listener_id = on_key_pressed.listen(this, &RenderSystem::on_key);
    resize_listener_id = on_resize.listen(this, &RenderSystem::on_framebuffer_resize);

    // The render system shouldn't pause
    set_paused(false);
}

void RenderSystem::ui_initialize() {
    // Initialize the user interface
    ui.initialize(window);
}

void RenderSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_RELEASE) {
        return;
    }

    if (g_player.dead()) {
        ui.get_death_screen().handle_key(key, action);
        return;
    }

    switch (key) {
        case GLFW_KEY_F4:
            debug_collision = !debug_collision;
            break;
        default:
            break;
    }
}

void RenderSystem::render_performance_metrics() {
    constexpr float window_width_hud = 200.f;
    constexpr float window_height_hud = 90.f;
    constexpr float padding = 10.f;

    ImGui::SetNextWindowPos(ImVec2(padding, padding + 120.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(window_width_hud, window_height_hud), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("PerfHUD", nullptr,
                 ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoMove);
    ImGui::Text("FPS: %d", fps);
    ImGui::Text("Frame time: %dms", static_cast<int>(frame_time));
    ImGui::Text("1%% low FPS: %d", static_cast<int>(one_percent_low));

    ImGui::End();
}

void RenderSystem::calculate_performance_metrics(float dt) {
    const int UPDATE_RATE = 250;
    time_passed += dt;

    if (fps == -1) {
        fps = static_cast<int>(1000 / time_passed);
        frame_time = dt;
        one_percent_low = static_cast<float>(fps);
    }

    // maintains running frame times
    frame_times.push_back(dt);
    if (time_passed < UPDATE_RATE) {  // update main values every 250ms or else too jittery
        frame_times.pop_front();
        return;
    }

    time_passed = 0;

    float sum = 0;
    for (const float t : frame_times) {
        sum += t;
    }

    frame_time = sum / static_cast<float>(frame_times.size());
    fps = static_cast<int>(1000 / frame_time);

    one_percent_low = 0;

    std::vector<float> sorted(frame_times.begin(), frame_times.end());  // copy so original is unmodified
    std::sort(sorted.begin(), sorted.end(), std::greater<float>());     // sort by slowest
    const int one_percent_idx =
        max(1, static_cast<int>(static_cast<float>(sorted.size()) * 0.01f));  // index of lowest 1% frames
    for (int i = 0; i < one_percent_idx; i++) {
        one_percent_low += sorted[i];
    }
    one_percent_low /= static_cast<float>(one_percent_idx);
    one_percent_low = 1000.0f / one_percent_low;  // convert to fps
}

void RenderSystem::post_processing_light(float dt) {
    auto view_matrix = mat4(1.f);
    view_matrix[3] = vec4(-g_player.transform().position, 0.f, 1.f);
    auto projection_matrix = g_player.get_projection_matrix(aspect_ratio);
    auto inv_vp = glm::inverse(projection_matrix * view_matrix);

    // Only fire the flashlight if the player is holding it
    const float flash_length = g_player.is_holding_item("FLASHLIGHT") ? 200.f : 0.f;

    const float max_fog_radius = 50.0f;
    const float target_fog_radius = g_player.in_region("DesertMaze") ? max_fog_radius : 0.0f;
    const float transition_speed = 50.f;  // Units per second

    // Smoothly interpolate towards target
    if (current_fog_radius < target_fog_radius) {
        current_fog_radius = min(current_fog_radius + transition_speed * (dt / 1000.f), target_fog_radius);
    } else if (current_fog_radius > target_fog_radius) {
        current_fog_radius = max(current_fog_radius - transition_speed * (dt / 1000.f), target_fog_radius);
    }

    for (const auto& layer_idx : light_layers) {
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers.back().first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers.back());
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable(GL_BLEND);

        // --- 1. Ambient Light ---
        glBlendFunc(GL_SRC_ALPHA,
                    GL_ONE_MINUS_SRC_ALPHA);  // Alpha blending: Allows transparency
        auto program = shaders.at("light");
        glUseProgram(program);
        glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);

        bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
        bind_texture(program, "screenTexture", frame_buffers[layer_idx].second, 0);

        // Matrices
        bind_uniform(program, "invViewProjection", inv_vp);

        // Player position
        bind_uniform(program, "playerPos", g_player.transform().position);
        // Ambient colour
        bind_uniform(program, "ambientColour", TimeSystem::get_instance()->get_ambient_colour());

        // Fog of war settings
        // Use smoothly interpolated fog radius for gradual transition
        const vec4 fog_color = vec4(0.0f, 0.0f, 0.0f, 1.0f);  // Black fog
        bind_uniform(program, "fogRadius", current_fog_radius);
        bind_uniform(program, "maxFogRadius", max_fog_radius);
        bind_uniform(program, "fogColor", fog_color);

        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();

        // --- 2. Flashlight ---
        if (flash_length > 0.f &&
            std::find(flashlight_layers.begin(), flashlight_layers.end(), layer_idx) != flashlight_layers.end()) {
            // Render player silhouette only to the stencil buffer
            glEnable(GL_STENCIL_TEST);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            glStencilMask(0xFF);
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glDisable(GL_DEPTH_TEST);
            gl_has_errors();

            // only call this when player not dead
            if (!g_player.dead()) {
                const auto& model_matrix = to_optimized_model_matrix(g_player.transform());
                const float bottom_y = get_bottom_y(g_player.entity(), model_matrix);
                render_sprite(g_player.sprite(), model_matrix, g_player.get_view_matrix(), projection_matrix, bottom_y,
                              vec4(1.f), true);
            }
            // Re-enable color and setup stencil mask for the flashlight quad
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glStencilMask(0x00);
            glStencilFunc(GL_NOTEQUAL, 1, 0xFF);

            glBlendFunc(GL_ONE, GL_ONE);  // Additive blending for light accumulation

            auto flash_program = shaders.at("flashlight");
            glUseProgram(flash_program);

            glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
            bind_vertices(flash_program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
            bind_texture(flash_program, "screenTexture", frame_buffers[layer_idx].second, 0);

            bind_uniform(flash_program, "invViewProjection", inv_vp);
            bind_uniform(flash_program, "playerPos", g_player.transform().position);
            bind_uniform(flash_program, "flashDir", g_player.last_direction);
            bind_uniform(flash_program, "flashLength", flash_length);
            bind_uniform(flash_program, "flashAngle", cosf(glm::radians(30.f)));
            bind_uniform(flash_program, "flashColor", vec4(1.f, 1.f, 0.8f, 1.f));

            glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
            gl_has_errors();

            glDisable(GL_STENCIL_TEST);
        }

        std::swap(frame_buffers[layer_idx], frame_buffers.back());
        std::swap(render_buffers[layer_idx], render_buffers.back());
    }
}

void RenderSystem::post_processing_outline() {
    auto game_view_matrix = g_player.get_view_matrix();                          // Camera transform
    auto game_projection_matrix = g_player.get_projection_matrix(aspect_ratio);  // Orthographic (2D, no perspective)

    // 1. Clear stencil bits, sprite -> current stencil buffer
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[static_cast<int>(LayerType::EFFECTS)].first);
    glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[static_cast<int>(LayerType::EFFECTS)]);

    // See https://learnopengl.com/Advanced-OpenGL/Stencil-testing for more details
    glEnable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);
    // Avoid drawing the sprite since we only want to write to stencil buffer
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    gl_has_errors();

    registry.outlines.for_each([&](const Entity& entity, const Outline& outline) {
        const auto& sprite = registry.sprites.get(entity);
        auto transform = registry.transforms.get(entity);
        auto model_matrix = to_optimized_model_matrix(transform);
        const auto& tween = registry.tweens.get_const_optional(entity);
        if (tween.has_value()) {
            const auto& state = tween.value().get().curr_state;
            model_matrix = state.post_model * model_matrix * state.pre_model;
        }
        const float bottom_y = get_bottom_y(entity, model_matrix);
        render_sprite(sprite, model_matrix, game_view_matrix, game_projection_matrix, bottom_y, outline.color, true);
    });

    // 2. Render outline with stencil mask
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilMask(0x00);
    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    gl_has_errors();

    registry.outlines.for_each([&](const Entity& entity, const Outline& outline) {
        const auto& sprite = registry.sprites.get(entity);
        auto transform = registry.transforms.get(entity);
        auto model_matrix = to_optimized_model_matrix(transform);
        const auto& tween = registry.tweens.get_const_optional(entity);
        if (tween.has_value()) {
            const auto& state = tween.value().get().curr_state;
            model_matrix = state.post_model * model_matrix * state.pre_model;
        }
        model_matrix =
            model_matrix * mat3{{1.f + outline.size, 0.f, 0.f}, {0.f, 1.f + outline.size, 0.f}, {0.f, 0.f, 1.f}};
        const bool is_flat_view = std::find(flat_view_layers.begin(), flat_view_layers.end(),
                                            static_cast<int>(sprite.layer)) != flat_view_layers.end();
        const auto& view_matrix = is_flat_view ? flat_view_matrix : game_view_matrix;
        const auto& projection_matrix = is_flat_view ? flat_projection_matrix : game_projection_matrix;

        render_outline(sprite, model_matrix, view_matrix, projection_matrix, outline);
    });

    glDisable(GL_STENCIL_TEST);
    gl_has_errors();
}

void RenderSystem::post_processing(float dt) {
    post_processing_light(dt);
    post_processing_outline();
}

// Composite Layers to Screen
void RenderSystem::draw() {
    // Bind frame buffer to default screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, width, height);
    glClearColor(0.f, 1.f, 0.f, 1.f);  // Clears screen to green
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

    for (int i = 0; i < max_layers; i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        bind_texture(program, "screenTexture", frame_buffers[i].second, 0);
        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();
    }

    draw_death_vignette_overlay();
}

void RenderSystem::draw_death_vignette_overlay() {
    if (!g_player.dead()) {
        return;
    }

    const float progress = get_death_vignette_progress();
    if (progress <= 0.f) {
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    auto program = shaders.at("death_vignette");
    glUseProgram(program);
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
    bind_uniform(program, "vignetteStrength", progress * death_vignette_max_alpha);
    bind_uniform(program, "vignetteRadius", death_vignette_radius);
    bind_uniform(program, "vignetteSoftness", death_vignette_softness);
    glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Called every frame
void RenderSystem::step(float dt) {
    apply_pending_resize();

    if (Game::get_instance()->state != Game::State::START_SCREEN) {
        if (Game::get_instance()->state == Game::State::PAUSED && !pause_screen.is_active()) {
            if (!ui.get_old_man_screen().is_active() && !ui.get_note_window().should_draw_when_paused()) {
                pause_screen.show();
            }
        } else if (Game::get_instance()->state == Game::State::PLAYING && pause_screen.is_active()) {
            pause_screen.hide();
        }

        pause_screen.update(dt);  //  drives the slide animation

        render();             // Render all layers to framebuffers
        post_processing(dt);  // Perform post-processing to any framebuffers
        draw();               // Composite layers to screen

        pause_screen.draw();  //  after draw() so it renders on top

        if (is_death_prompt_visible() && !ui.get_death_screen().is_active()) {
            ui.get_death_screen().show();
        } else if (!is_death_prompt_visible() && ui.get_death_screen().is_active()) {
            ui.get_death_screen().hide();
        }

        ui.get_old_man_screen().draw();

        calculate_performance_metrics(dt);  // Calculates fps, frame time, and 1% lowest
        ui.render();                        // UI on top of everything
    }
    if (debug_collision) {
        render_transform_positions();
    }

    glfwSwapBuffers(window);  // Present the final image to display
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}

float RenderSystem::get_aspect_ratio() const {
    return aspect_ratio;
}

float RenderSystem::get_death_vignette_progress() const {
    if (!g_player.dead()) {
        return 0.f;
    }

    return clamp(g_player.get_death_elapsed_ms() / death_vignette_fade_duration_ms, 0.f, 1.f);
}

bool RenderSystem::is_death_prompt_visible() const {
    return g_player.dead() && get_death_vignette_progress() >= 1.f;
}

Texture& RenderSystem::query_texture(const std::string& sprite_name, bool suppress_warning) {
    if (textures.find(to_lower_case(sprite_name)) == textures.end()) {
        if (!suppress_warning) {
            logger.warn("Texture name '%s' cannot be found", sprite_name);
        }
        return textures.at("error");
    }
    return textures.at(to_lower_case(sprite_name));
}

GLuint RenderSystem::query_shader(const std::string& shader_name) {
    if (shaders.find(shader_name) == shaders.end()) {
        logger.error("Texture name '%s' cannot be found", shader_name);
        return shaders.at("error");
    }
    return shaders.at(shader_name);
}

std::string RenderSystem::get_system_name() {
    return "RenderSystem";
}

GLuint RenderSystem::pre_render_map(int map_width, int map_height, std::vector<TileInstance>& instances) {
    set_skip_gl_errors(true);

    // 1. Bind instanced vao
    glBindVertexArray(map_instance_vao);

    // 2. Create dedicated FBO for map rendering
    GLuint map_fbo;
    glGenFramebuffers(1, &map_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, map_fbo);

    // 3. Create texture to render map to
    GLuint world_texture_id;
    glGenTextures(1, &world_texture_id);
    glBindTexture(GL_TEXTURE_2D, world_texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, map_width, map_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, world_texture_id, 0);

    gl_has_errors();

    // 4. Set viewport
    glViewport(0, 0, map_width, map_height);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 5. Bind base geometry
    glBindBuffer(GL_ARRAY_BUFFER, tile_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tile_ibo_id);

    // 6. Setup position and mapSize (tells OpenGL how to read vertex
    // positions from the buffer)
    auto program = shaders.at("map");
    glUseProgram(program);
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(TileVertex), 0);
    bind_uniform(program, "mapSize", vec2(map_width, map_height));

    // 7. Group tiles by (layer, texture_id) for batched instanced rendering
    // Render in order from lowest to highest layer, with textures batched within each layer
    auto cmp = [](const std::pair<GLuint, int>& a, const std::pair<GLuint, int>& b) {
        // Lowest layer first
        if (a.second != b.second) {
            return a.second < b.second;
        }
        // Sort by texture_id for tiebreaker
        return a.first < b.first;
    };

    std::map<std::pair<GLuint, int>, std::vector<TileInstanceData>, decltype(cmp)> grouped_tiles(cmp);
    for (const auto& tile : instances) {
        // Use bools as ints for OpenGL
        grouped_tiles[{tile.texture_id, tile.layer}].push_back(
            {vec2(tile.dst_pos.x, tile.dst_pos.y), vec2(tile.size.x, tile.size.y), vec2(tile.src_pos.x, tile.src_pos.y),
             tile.h_flip ? 1 : 0, tile.v_flip ? 1 : 0, tile.diag_flip ? 1 : 0});
    }

    // 8. Render each texture batch with instancing
    GLuint instance_vbo;
    glGenBuffers(1, &instance_vbo);

    for (const auto& [key, tile_instances] : grouped_tiles) {
        // Bind instance vbo and attach data
        glBindBuffer(GL_ARRAY_BUFFER, instance_vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(tile_instances.size() * sizeof(TileInstanceData)),
                     tile_instances.data(), GL_STATIC_DRAW);

        // Setup instance attributes
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tile_ibo_id);
        bind_vertices(program, "inTileOffset", 2, GL_FLOAT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, tileOffset), true);
        bind_vertices(program, "inTileSize", 2, GL_FLOAT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, tileSize), true);
        bind_vertices(program, "inSrcOffset", 2, GL_FLOAT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, srcOffset), true);
        bind_vertices(program, "inHFlip", 1, GL_INT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, hFlip), true);
        bind_vertices(program, "inVFlip", 1, GL_INT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, vFlip), true);
        bind_vertices(program, "inDiagFlip", 1, GL_INT, GL_FALSE, sizeof(TileInstanceData),
                      offsetof(TileInstanceData, diagFlip), true);

        // Bind texture and draw
        bind_texture(program, "mapTexture", key.first, 0);
        glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, static_cast<int>(tile_instances.size()));
    }

    // 9. Clean up
    glDeleteBuffers(1, &instance_vbo);
    glDeleteVertexArrays(1, &map_instance_vao);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &map_fbo);
    set_skip_gl_errors(false);

    // Reset vao back to default
    glBindVertexArray(vao);
    textures["island"].set_id(world_texture_id);
    return world_texture_id;
}

int RenderSystem::get_window_width() {
    return width;
}

int RenderSystem::get_window_height() {
    return height;
}

int RenderSystem::get_logical_width() {
    return window_width;
}

int RenderSystem::get_logical_height() {
    return window_height;
}

void RenderSystem::recompute_culling_radius() {
    const float safe_aspect_ratio = aspect_ratio > 0.f ? aspect_ratio : 1.f;
    const float clamped_aspect_ratio = std::min(safe_aspect_ratio, GlobalPlayer::MAX_CAMERA_ASPECT_RATIO);
    const float half_vertical = g_player.fov() / 2.f;
    const float half_horizontal = half_vertical * clamped_aspect_ratio;

    culling_radius = glm::length(glm::vec2(half_horizontal, half_vertical));
}

float RenderSystem::get_culling_radius() const {
    return culling_radius;
}

void RenderSystem::on_framebuffer_resize(const int new_width, const int new_height) {
    if (new_width <= 0 || new_height <= 0) {
        return;
    }

    pending_width = new_width;
    pending_height = new_height;
    resize_pending = true;
}

void RenderSystem::apply_pending_resize() {
    if (!resize_pending) {
        return;
    }

    resize_pending = false;
    width = pending_width;
    height = pending_height;
    aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    recompute_culling_radius();
    flat_projection_matrix = ortho(0.f, static_cast<float>(width), 0.f, static_cast<float>(height), -10000.f, 10000.f);

    glViewport(0, 0, width, height);
    gl_create_layer_buffers();
    logger.info("Resized framebuffer to (%d, %d)", width, height);
}

vec2 RenderSystem::get_world_size(vec2 curr_size, float image_aspect_ratio) {
    // If there are no given parameters, use default size loaded from config
    if (curr_size == vec2(-1.f)) {
        curr_size = default_size;
    }

    // Construct the missing parameters (i.e: -1.f) based on aspect ratio
    vec2 size;
    size.x = curr_size.x == -1.f ? curr_size.y * image_aspect_ratio : curr_size.x;
    size.y = curr_size.y == -1.f ? curr_size.x / image_aspect_ratio : curr_size.y;
    return size;
}

vec2 RenderSystem::normalized_to_screen_position(const vec2& normalized_position) const {
    return {normalized_position.x * static_cast<float>(width), normalized_position.y * static_cast<float>(height)};
}

vec2 RenderSystem::get_default_size() {
    return default_size;
}

void RenderSystem::toggle_debug_render() {
    debug_render = !debug_render;
}

float RenderSystem::get_bottom_y(Entity entity, const mat3& model_matrix) const {
    if (registry.colliders.has(entity)) {
        Collider col = registry.colliders.get(entity);
        AABB box = col.box;
        if (col.mesh_bounds.find(CollisionType::MOVEMENT) != col.mesh_bounds.end()) {
            box = PhysicsSystem::generate_aabb_from_mesh(col.mesh_bounds[CollisionType::MOVEMENT]);
        }
        const AABB world_box = PhysicsSystem::get_world_aabb(box, model_matrix);
        return std::min(
            {world_box.top_left.y, world_box.top_right.y, world_box.bottom_left.y, world_box.bottom_right.y});
    }

    // TODO(Leave)(Perry): should also offset by texture size I guess
    return model_matrix[2].y;  // Fallback to using the y translation of the model matrix
}

void RenderSystem::draw_fullscreen_texture(const std::string& texture_name) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    auto program = shaders.at("screen");
    glUseProgram(program);
    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
    bind_texture(program, "screenTexture", query_texture(texture_name).get_id(), 0);
    glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

vec2 RenderSystem::measure_text(const std::string& text, const std::string& font_name, float scale) {
    if (fonts.find(font_name) == fonts.end()) {
        return {0.f, 0.f};
    }

    const float line_height = static_cast<float>(fonts.at(font_name)['H'].size.y) * 1.4f * scale;
    float current_width = 0.f;
    float max_width = 0.f;
    float max_bearing = 0.f;
    int line_count = 1;

    for (const auto c : text) {
        if (c == '\n') {
            max_width = std::max(max_width, current_width);
            current_width = 0.f;
            line_count++;
            continue;
        }
        const auto& ch = fonts.at(font_name)[c];
        current_width += static_cast<float>(ch.advance >> 6) * scale;
        max_bearing = std::max(max_bearing, static_cast<float>(ch.bearing.y) * scale);
    }
    max_width = std::max(max_width, current_width);
    return {max_width, max_bearing + line_height * static_cast<float>(line_count - 1)};
}

void RenderSystem::draw_text_screen_space(const std::string& text, const std::string& font_name, float x, float y,
                                          float scale, vec4 color) {
    if (fonts.find(font_name) == fonts.end()) {
        logger.error("Font '%s' not found", font_name);
        return;
    }

    const vec2 size = measure_text(text, font_name, scale);
    // x = horizontal center, y = vertical center
    // offset left by half width, down by half ascender
    Transform tf;
    tf.position = {x - size.x * 0.5f, y - size.y * 0.5f};
    tf.scale = {scale, scale};
    tf.rotation = 0.f;

    Text t;
    t.data = text;
    t.font_name = font_name;
    t.color = color;
    t.layer = LayerType::UI;

    render_text(t, to_optimized_model_matrix(tf), flat_view_matrix, flat_projection_matrix, color);
}

void RenderSystem::draw_rect_screen_space(float cx, float cy, float w, float h, vec4 color) {
    static const float verts[] = {-1.f, -1.f, 1.f, -1.f, 1.f, 1.f, -1.f, 1.f};
    static const uint16_t idx[] = {0, 1, 2, 0, 2, 3};

    GLuint vbo, ibo;
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STREAM_DRAW);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    auto program = shaders.at("colored_rect");
    glUseProgram(program);

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);

    const mat4 proj = glm::ortho(0.f, static_cast<float>(width), 0.f, static_cast<float>(height), -1.f, 1.f);
    const mat4 view = mat4(1.f);

    bind_uniform(program, "viewMatrix", view);
    bind_uniform(program, "projectionMatrix", proj);
    bind_uniform(program, "tileOffset", vec2(cx, cy));
    bind_uniform(program, "tileSize", vec2(w, h));
    bind_uniform(program, "debugColor", color);

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();

    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
}

bool RenderSystem::load_image(const std::string& image_path, GLFWimage& image, std::vector<stbi_uc>& pixels) {
    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* raw_pixels = stbi_load(image_path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (raw_pixels == nullptr) {
        return false;
    }

    const auto pixel_count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * STBI_rgb_alpha;
    pixels.assign(raw_pixels, raw_pixels + pixel_count);
    stbi_image_free(raw_pixels);

    image.width = width;
    image.height = height;
    image.pixels = pixels.data();
    return true;
}

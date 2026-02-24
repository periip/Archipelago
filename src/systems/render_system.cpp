#include "systems/render_system.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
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
    gl_initialize();

    // Initialize the user interface
    ui.initialize(window);

    const int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);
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
                                 const mat4& projection_matrix, const vec4& color) {
    // 1. Bind buffer

    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    std::vector<SpriteVertex> vbo_copy = (sprite_vbo);

    // const vec2 sgd = texture.get_tex_size();

    // const vec2 grid_loc = vec2(1, 0);

    // const float grid_size_x = 1.f / sgd.x;
    // const float grid_size_y = 1.f / sgd.y;

    // vbo_copy.at(0).tex_coord = vec2(grid_loc.x * grid_size_x, (grid_loc.y + 1.f) * grid_size_y);
    // vbo_copy.at(1).tex_coord = vec2((grid_loc.x + 1.f) * grid_size_x, (grid_loc.y + 1.f) * grid_size_y);
    // vbo_copy.at(2).tex_coord = vec2((grid_loc.x + 1.f) * grid_size_x, grid_loc.y * grid_size_y);
    // vbo_copy.at(3).tex_coord = vec2(grid_loc.x * grid_size_x, grid_loc.y * grid_size_y);

    const vec2 img_loc = texture.get_img_loc();
    const vec2 text_size = texture.get_tex_size();
    const vec2 img_size = texture.get_size();

    const float tex_coord_x = img_loc.x/img_size.x;
    const float tex_coord_y = img_loc.y/img_size.y;

    const float tex_size_x = text_size.x/img_size.x;
    const float tex_size_y = text_size.y/img_size.y;

    vbo_copy.at(0).tex_coord = vec2(tex_coord_x, tex_coord_y + tex_size_y);
    vbo_copy.at(1).tex_coord = vec2(tex_coord_x + tex_size_x, tex_coord_y + tex_size_y);
    vbo_copy.at(2).tex_coord = vec2(tex_coord_x + tex_size_x, tex_coord_y);
    vbo_copy.at(3).tex_coord = vec2(tex_coord_x, tex_coord_y);

    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(sizeof(SpriteVertex) * vbo_copy.size()),
                    vbo_copy.data());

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
    bind_uniform(program, "spriteColor", color);
    // TODO(Blake): Bind the extra subspace information to shader

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();

    // TO REVIEW i don't know if this step is needed
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(sizeof(SpriteVertex) * sprite_vbo.size()),
                    sprite_vbo.data());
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

    for (int layer_idx = 0; layer_idx < max_layers; layer_idx++) {
        // Binds layer i's framebuffer (render to texture, not screen)
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[layer_idx].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[layer_idx]);
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        // Check if we should do depth test for this layer
        if (std::find(depth_test_layers.begin(), depth_test_layers.end(), layer_idx) != depth_test_layers.end()) {
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
        } else {
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
        }

        auto& scene_objects = layers[layer_idx];
        // Renders each scene object in this layer
        for (const auto& scene_object : scene_objects) {
            render_sprite(textures.at(scene_object.sprite_name), scene_object.transform, view_matrix,
                          projection_matrix);
        }

        registry.sprites.for_each([&](const Entity& entity, Sprite& sprite) {
            // Check if it is our current layer target
            if (static_cast<int>(sprite.layer) != layer_idx) {
                return;
            }

            if (!registry.transforms.has(entity)) {
                logger.error("Entity %d does not have transform data, cannot be rendered", entity.id());
                return;
            }

            auto transform = registry.transforms.get(entity);
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                transform.position += tween.curr_state.transform.position;
                transform.scale *= tween.curr_state.transform.scale;
                transform.rotation += tween.curr_state.transform.rotation;
                render_sprite(sprite.texture, transform, view_matrix, projection_matrix, tween.curr_state.color);
            } else {
                render_sprite(sprite.texture, transform, view_matrix, projection_matrix);
            }
        });
    }
}

void RenderSystem::post_processing() {
    for (int i = 0; i < 3; i++) {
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

    for (int i = 0; i < max_layers; i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        bind_texture(program, "screenTexture", frame_buffers[i].second, 0);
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
    glfwSwapBuffers(window);  // Present the final image to display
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

vec2 RenderSystem::get_default_size(float image_aspect_ratio) {
    vec2 size;
    size.x = default_size.x == -1.f ? default_size.y * image_aspect_ratio : default_size.x;
    size.y = default_size.y == -1.f ? default_size.x / image_aspect_ratio : default_size.y;
    return size;
}

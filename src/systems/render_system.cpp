#include "systems/render_system.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"  // Subscribe to key events
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/utilities.hpp"
#include "json/common.hpp"
#include "systems/world_system.hpp"

// Cleans up GLFW when RenderSystem is destroyed
RenderSystem::~RenderSystem() {
    // Unsubscribe from events when clean up
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }

    imgui_shutdown();  // shutdown ui before the window (ImGui needs the OpenGL
                       // context to still be alive when it cleans up)
    glfwDestroyWindow(window);
    glfwTerminate();
}

void RenderSystem::initialize(Config a_config) {
    logger = Logger("RenderSystem", LoggerCategory::System);
    config = std::move(a_config);
    gl_initialize();

    // Initialize ImGui state
    show_inventory_window = false;
    show_crafting_window = false;
    // show_inventory_window = true; // for testing
    // show_crafting_window = true; // for testing

    imgui_initialize();

    // Subscribe to keyboard events for UI toggling
    key_listener_id = on_key_pressed.listen(this, &RenderSystem::imgui_on_key);
    logger.info(format("Registered key listener with ID: %d", key_listener_id));

    int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);

    logger.info(format("Successfully initialized RenderSystem with priority %d",
                       a_priority));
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
void RenderSystem::render_sprite(const Texture& texture,
                                 const Transform& transform) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    GLuint position_loc = glGetAttribLocation(program, "inPosition");
    assert(position_loc >= 0);
    glEnableVertexAttribArray(position_loc);
    glVertexAttribPointer(position_loc, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SpriteVertex), (void*)0);
    gl_has_errors();
    GLuint texcoord_loc = glGetAttribLocation(program, "inTexCoord");
    assert(texcoord_loc >= 0);
    glEnableVertexAttribArray(texcoord_loc);
    glVertexAttribPointer(texcoord_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(SpriteVertex),
                          (void*)(offsetof(SpriteVertex, tex_coord)));
    gl_has_errors();

    // 4. Bind texture to shader
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.get_id());
    gl_has_errors();

    // 5. Bind uniforms (specifically modelMatrix) to shader
    auto model_matrix = to_model_matrix(transform);
    auto model_matrix_loc = glGetUniformLocation(program, "modelMatrix");
    glUniformMatrix4fv(model_matrix_loc, 1, GL_FALSE, (float*)&model_matrix);

    auto view_matrix = mat4(1.f);  // Camera transform
    auto view_matrix_loc = glGetUniformLocation(program, "viewMatrix");
    glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, (float*)&view_matrix);

    auto projection_matrix = mat4(1.f);  // Orthographic (2D, no perspective)
    projection_matrix = ortho(0.f, (float)width, 0.f, (float)height, -1.f, 1.f);
    auto projection_matrix_loc =
        glGetUniformLocation(program, "projectionMatrix");
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE,
                       (float*)&projection_matrix);

    // Passes texture dimensions to shader
    auto texture_size_loc = glGetUniformLocation(program, "sampleTextureSize");
    glUniform2f(texture_size_loc, texture.get_width(), texture.get_height());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, sprite_ibo.size(), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Render all layers
void RenderSystem::render() {
    // Render static objects from scene
    auto layers = scenes.at("test_scene")
                      .get<std::vector<std::vector<SceneObject>>>("layers");
    if (layers.size() > max_layers) {
        logger.fatal(
            "Number of layers is larger than maximum layers, quitting");
        assert(false);
    }

    for (int i = 0; i < layers.size(); i++) {
        // logger.debug(format("Rendering layer %d...", i));
        // glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        // Binds layer i's framebuffer (render to texture, not screen)
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[i]);
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(
            GL_SRC_ALPHA,
            GL_ONE_MINUS_SRC_ALPHA);  // Alpha blending: Allows transparency

        auto& scene_objects = layers[i];
        // Renders each scene object in this layer
        for (const auto& scene_object : scene_objects) {
            render_sprite(textures.at(scene_object.sprite_name),
                          scene_object.transform);
        }
    }

    // Let's render all things to layer 1 for now (switches to the "Objects"
    // layer)
    glBindFramebuffer(GL_FRAMEBUFFER,
                      frame_buffers[(int)LayerType::Objects].first);
    glBindRenderbuffer(GL_RENDERBUFFER,
                       render_buffers[(int)LayerType::Objects]);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    auto& entities = registry.textures.entities;
    auto& components = registry.textures.components;
    for (int i = 0; i < registry.textures.size();
         i++) {  // Loop through all entities with Texture components
        auto& entity = entities[i];
        auto& texture = components[i];
        if (!registry.motions.has(entity)) {
            logger.error(format(
                "Entity %d does not have motion data, cannot be rendered"));
            continue;
        }
        // Motion -> Transform -> renders sprite
        auto& motion = registry.motions.get(entity);
        Transform transform(vec3(motion.position, 0.f), motion.scale,
                            vec3(0.f, 0.f, motion.angle));
        render_sprite(texture, transform);
    }
}

// Composite Layers to Screen
void RenderSystem::draw() {
    auto layers = scenes.at("test_scene")
                      .get<std::vector<std::vector<SceneObject>>>("layers");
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
    GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    assert(in_position_loc >= 0);
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(ScreenVertex), (void*)0);

    gl_has_errors();
    for (int i = 0; i < layers.size(); i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
        gl_has_errors();
        glDrawElements(GL_TRIANGLES, screen_ibo.size(), GL_UNSIGNED_SHORT,
                       nullptr);
        gl_has_errors();
    }
}

// Called every frame
void RenderSystem::step(float dt) {
    render();                 // Render all layers to framebuffers
    draw();                   // Composite layers to screen
    imgui_render();           // UI on top of everything
    glfwSwapBuffers(window);  // Present the final image to display
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}

Texture& RenderSystem::query_texture(const std::string& sprite_name) {
    if (textures.find(sprite_name) == textures.end()) {
        logger.error(
            format("Texture name '%s' cannot be found", sprite_name.c_str()));
        return textures.at("error");
    }
    return textures.at(sprite_name);
}

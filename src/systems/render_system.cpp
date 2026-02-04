#include "systems/render_system.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/utilities.hpp"
#include "json/common.hpp"
#include "systems/world_system.hpp"
#include "tween/keyframe.hpp"

RenderSystem::~RenderSystem() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void RenderSystem::initialize(Config a_config) {
    logger = Logger("RenderSystem");
    config = std::move(a_config);
    gl_initialize();
    int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);

    logger.info(format("Successfully initialized RenderSystem with priority %d",
                       a_priority));
}

mat4 RenderSystem::to_model_matrix(const Transform& transform) {
    mat4 model = mat4(1.f);
    model = translate(model, transform.position);
    model = rotate(model, radians(transform.rotation.z), vec3(0.f, 0.f, 1.f));
    model = scale(model, vec3(transform.scale, 1.f));
    return model;
}

void RenderSystem::render_sprite(const Texture& texture,
                                 const Transform& transform,
                                 const Keyframe& keyframe) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input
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

    auto view_matrix = mat4(1.f);
    auto view_matrix_loc = glGetUniformLocation(program, "viewMatrix");
    glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, (float*)&view_matrix);

    auto projection_matrix = mat4(1.f);
    projection_matrix = ortho(0.f, (float)width, 0.f, (float)height, -1.f, 1.f);
    auto projection_matrix_loc =
        glGetUniformLocation(program, "projectionMatrix");
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE,
                       (float*)&projection_matrix);

    auto texture_size_loc = glGetUniformLocation(program, "sampleTextureSize");
    glUniform2f(texture_size_loc, texture.get_width(), texture.get_height());

    // auto tween_after_matrix = to_model_matrix(
    //     Transform(keyframe.position, vec2(1.f), keyframe.rotation));
    // auto tween_after_matrix_loc =
    //     glGetUniformLocation(program, "tweenAfterMatrix");
    // glUniformMatrix4fv(tween_after_matrix_loc, 1, GL_FALSE,
    //                    (float*)&tween_after_matrix);

    // auto tween_before_matrix =
    //     to_model_matrix(Transform(vec3(0.f), keyframe.scale, vec3(0.f)));
    // auto tween_before_matrix_loc =
    //     glGetUniformLocation(program, "tweenBeforeMatrix");
    // glUniformMatrix4fv(tween_before_matrix_loc, 1, GL_FALSE,
    //                    (float*)&tween_before_matrix);

    auto sprite_color_loc = glGetUniformLocation(program, "spriteColor");
    glUniform4fv(sprite_color_loc, 1, value_ptr(keyframe.color));

    // 6. Draw
    glDrawElements(GL_TRIANGLES, sprite_ibo.size(), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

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
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[i]);
        glClearColor(0.f, 0.f, 0.f, 0.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        auto& scene_objects = layers[i];
        for (const auto& scene_object : scene_objects) {
            render_sprite(textures.at(scene_object.sprite_name),
                          scene_object.transform);
        }
    }

    // Let's render all things to layer 1 for now
    glBindFramebuffer(GL_FRAMEBUFFER,
                      frame_buffers[(int)LayerType::Objects].first);
    glBindRenderbuffer(GL_RENDERBUFFER,
                       render_buffers[(int)LayerType::Objects]);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    auto& entities = registry.textures.entities;
    auto& components = registry.textures.components;
    for (int i = 0; i < registry.textures.size(); i++) {
        auto& entity = entities[i];
        auto& texture = components[i];
        if (!registry.motions.has(entity)) {
            logger.error(format(
                "Entity %d does not have motion data, cannot be rendered"));
            continue;
        }
        auto& motion = registry.motions.get(entity);

        Transform transform(vec3(motion.position, 0.f), motion.scale,
                            vec3(0.f, 0.f, motion.angle));
        if (registry.tweens.has(entity)) {
            auto& tween = registry.tweens.get(entity);
            transform.position += tween.curr_state.position;
            transform.scale *= tween.curr_state.scale;
            transform.rotation += tween.curr_state.rotation;
            render_sprite(texture, transform, tween.curr_state);
        } else {
            render_sprite(texture, transform);
        }
    }
}

void RenderSystem::draw() {
    auto layers = scenes.at("test_scene")
                      .get<std::vector<std::vector<SceneObject>>>("layers");
    // Bind frame buffer to default screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glClearColor(1.f, 1.f, 1.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    glActiveTexture(GL_TEXTURE0);
    auto program = shaders.at("screen");
    glUseProgram(program);
    GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    assert(in_position_loc >= 0);
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(ScreenVertex), (void*)0);

    gl_has_errors();
    for (int i = 0; i < layers.size(); i++) {
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
        gl_has_errors();
        glDrawElements(GL_TRIANGLES, screen_ibo.size(), GL_UNSIGNED_SHORT,
                       nullptr);
        gl_has_errors();
    }
}

void RenderSystem::step(float dt) {
    render();
    draw();
    glfwSwapBuffers(window);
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

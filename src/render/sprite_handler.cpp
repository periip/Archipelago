#include "sprite_handler.hpp"

#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "render/layers.hpp"
#include "systems/render_system.hpp"

Logger SpriteHandler::logger("SpriteHandler", LoggerCategory::Render);

Sprite SpriteHandler::create_sprite(const std::string& texture_name, LayerType layer, glm::vec2 anchor, int channel,
                                    int frame) {
    Sprite sprite{layer, channel, frame, anchor, RenderSystem::get_instance()->query_texture(texture_name)};
    sprite.texture.set_img_loc(sprite.channel, sprite.frame);
    return sprite;
}

Sprite SpriteHandler::create_sprite(Texture& texture, LayerType layer, glm::vec2 anchor, int channel, int frame) {
    Sprite sprite{layer, channel, frame, anchor, texture};
    sprite.texture.set_img_loc(sprite.channel, sprite.frame);
    return sprite;
}

Sprite SpriteHandler::create_sprite(const Sprite& sprite, LayerType layer, glm::vec2 anchor) {
    return {layer, sprite.channel, sprite.frame, anchor, sprite.texture};
}

void SpriteHandler::set_texture_of_sprite(Sprite& sprite, const std::string& texture_name, int channel,
                                          int start_frame) {
    // Updates channel and frame if needed
    if (channel != -1) {
        sprite.channel = channel;
    }
    if (start_frame != -1) {
        sprite.frame = start_frame;
    }

    sprite.texture = RenderSystem::get_instance()->query_texture(texture_name);
    sprite.texture.set_img_loc(sprite.channel, sprite.frame);
}

bool SpriteHandler::set_channel_of_sprite(Sprite& sprite, int channel, int start_frame, bool strict) {
    if (sprite.channel == channel && start_frame == -1) {
        return true;
    }

    sprite.channel = channel, sprite.frame = start_frame == -1 ? sprite.frame : start_frame;
    return sprite.texture.set_img_loc(sprite.channel, sprite.frame, strict);
}

bool SpriteHandler::set_frame_of_sprite(Sprite& sprite, int frame, bool strict) {
    if (sprite.frame == frame) {
        return true;
    }

    sprite.frame = frame;
    return sprite.texture.set_img_loc(sprite.channel, sprite.frame, strict);
}

#include "sprite_handler.hpp"

#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "render/layers.hpp"
#include "systems/render_system.hpp"

Logger SpriteHandler::logger("SpriteHandler", LoggerCategory::Render);

Sprite SpriteHandler::create_sprite(const std::string& texture_name, LayerType layer, glm::vec2 anchor) {
    // TODO(Alex): Add animation support
    return {layer, 0, 1, 0, 1, anchor, RenderSystem::get_instance()->query_texture(texture_name)};
}

Sprite SpriteHandler::create_sprite(Texture& texture, LayerType layer, glm::vec2 anchor) {
    // TODO(Alex): Add animation support
    return {layer, 0, 1, 0, 1, anchor, texture};
}

Sprite SpriteHandler::create_sprite(const Sprite& sprite, LayerType layer, glm::vec2 anchor) {
    return {layer, sprite.channel, sprite.max_channels, sprite.frame, sprite.max_frame, anchor, sprite.texture};
}

void SpriteHandler::change_texture_of_sprite(Sprite& sprite, const std::string& texture_name) {
    // TODO(Alex): Add animation support
    sprite.texture = RenderSystem::get_instance()->query_texture(texture_name);
}

void SpriteHandler::change_channel_of_sprite(Sprite& sprite, int channel) {
    // TODO(Alex): Add animation support
    if (channel >= sprite.max_channels) {
        logger.fatal("Cannot switch to channel %d (maximum channel is [0, %d])", channel, sprite.max_channels - 1);
        assert(false);
    }
    sprite.channel = channel;
}

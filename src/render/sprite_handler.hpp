#pragma once

#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "render/anchors.hpp"
#include "render/texture.hpp"

class SpriteHandler {
    static Logger logger;

public:
    static Sprite create_sprite(const std::string& texture_name, LayerType layer, Anchor anchor = Anchors::CENTER);
    static Sprite create_sprite(Texture& texture, LayerType layer, Anchor anchor = Anchors::CENTER);
    static Sprite create_sprite(const Sprite& sprite, LayerType layer, Anchor anchor = Anchors::CENTER);
    static void change_texture_of_sprite(Sprite& sprite, const std::string& texture_name);
    static void change_channel_of_sprite(Sprite& sprite, int channel);
};

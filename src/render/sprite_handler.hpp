#pragma once

#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "render/texture.hpp"

class SpriteHandler {
    static Logger logger;

public:
    static Sprite create_sprite(const std::string& texture_name, LayerType layer, glm::vec2 anchor = {0.f, 0.f},
                                int channel = 0, int frame = 0);
    static Sprite create_sprite(Texture& texture, LayerType layer, glm::vec2 anchor = {0.f, 0.f}, int channel = 0,
                                int frame = 0);
    static Sprite create_sprite(const Sprite& sprite, LayerType layer, glm::vec2 anchor = {0.f, 0.f});
    static void set_texture_of_sprite(Sprite& sprite, const std::string& texture_name, int channel = -1,
                                      int start_frame = -1);
    static bool set_channel_of_sprite(Sprite& sprite, int channel, int start_frame = -1, bool strict = false);
    static bool set_frame_of_sprite(Sprite& sprite, int frame, bool strict = false);
};

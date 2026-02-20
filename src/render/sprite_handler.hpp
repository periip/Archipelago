#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "render/texture.hpp"

class SpriteHandler {
    static Logger logger;

public:
    static Sprite create_sprite(const std::string& texture_name, LayerType layer, glm::vec2 anchor = glm::vec2(0, 0));
    static Sprite create_sprite(Texture& texture, LayerType layer, glm::vec2 anchor = glm::vec2(0, 0));
    static Sprite create_sprite(const Sprite& sprite, LayerType layer, glm::vec2 anchor = glm::vec2(0, 0));
    static void change_texture_of_sprite(Sprite& sprite, const std::string& texture_name);
    static void change_channel_of_sprite(Sprite& sprite, int channel);
};

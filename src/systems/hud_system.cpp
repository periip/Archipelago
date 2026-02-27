#include "hud_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/render_system.hpp"

void HUDSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    last_hp = GlobalPlayer::STARTING_HP;
    update_hearts(GlobalPlayer::STARTING_HP);
    logger.info("HUDSystem initialized");
}

void HUDSystem::step(float /*dt*/) {
    if (!registry.healths.has(g_player.entity())) {
        return;
    }

    const int current_hp = registry.healths.get(g_player.entity()).hp;
    if (current_hp == last_hp) {
        return;
    }

    update_hearts(current_hp);
    last_hp = current_hp;
}

void HUDSystem::update_hearts(int hp) {
    hp = std::clamp(hp, GlobalPlayer::MIN_HP, GlobalPlayer::MAX_HP);

    for (const auto& entity : heart_entities) {
        registry.remove_all_components_of(entity);
    }
    heart_entities.clear();

    auto screen_height = static_cast<float>(RenderSystem::get_instance()->get_window_height());
    const float x_start = 0.f;
    const float spacing = 25.f;
    const float scale = 3.f;

    // determine which heart sprite to use for slot[i]
    // 2 hp = 1 heart
    for (int i = 0; i < GlobalPlayer::MAX_HP; i += 2) {
        std::string sprite_name;
        const int threshold = i;

        if (hp >= threshold + 2) {
            sprite_name = "character/heart_full";
        } else if (hp >= threshold + 1) {
            sprite_name = "character/heart_half";
        } else {
            sprite_name = "character/heart_empty";
        }

        auto entity = Entity();
        registry.sprites.insert(entity, SpriteHandler::create_sprite(sprite_name, LayerType::UI, Anchors::TOP_LEFT));
        const vec2 position = vec2(x_start + static_cast<float>(i + (i % 2)) * spacing, screen_height);
        registry.transforms.emplace(entity, position, 0.f, vec2(scale));

        heart_entities.push_back(entity);
    }

    logger.info("Updated heart UI: %d/%d hp", hp, GlobalPlayer::MAX_HP);
}

std::string HUDSystem::get_system_name() {
    return "HUDSystem";
}

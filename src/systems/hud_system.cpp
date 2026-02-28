#include "hud_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/render_system.hpp"

// Hotbar layout constants
static constexpr float SLOT_CENTER_X = 512.f;     // center slot x
static constexpr float SLOT_SPACING = 80.f;       // px between slots
static constexpr float SLOT_Y = 0.f;              // y offset from bottom anchor
static constexpr float SLOT_SCALE = 20.f;         // outer frame scale
static constexpr float HIGHLIGHT_SCALE = 16.f;    // inner highlight frame scale
static constexpr float HIGHLIGHT_Y_OFFSET = 8.f;  // shift highlight up to center it
static constexpr float HEART_X_START = 0.f;       // start px of the first heart
static constexpr float HEART_SPACING = 25.f;      // px between hearts
static constexpr float HEART_SCALE = 3.f;         // heart scale

void HUDSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    last_hp = GlobalPlayer::STARTING_HP;
    update_hearts(GlobalPlayer::STARTING_HP);
    update_slots();
    logger.info("HUDSystem initialized");
}

void HUDSystem::step(float /*dt*/) {
    // --- Heart update ---
    if (registry.healths.has(g_player.entity())) {
        const int current_hp = registry.healths.get(g_player.entity()).hp;
        if (current_hp != last_hp) {
            update_hearts(current_hp);
            last_hp = current_hp;
        }
    }

    // --- Highlight update ---
    update_highlight(PlayerControlSystem::get_instance()->get_active_slot());
}

void HUDSystem::update_hearts(int hp) {
    hp = std::clamp(hp, GlobalPlayer::MIN_HP, GlobalPlayer::MAX_HP);

    for (const auto& entity : heart_entities) {
        registry.remove_all_components_of(entity);
    }
    heart_entities.clear();

    auto screen_height = static_cast<float>(RenderSystem::get_instance()->get_window_height());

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
        const vec2 position = vec2(HEART_X_START + static_cast<float>(i + (i % 2)) * HEART_SPACING, screen_height);
        registry.transforms.emplace(entity, position, 0.f, vec2(HEART_SCALE));

        heart_entities.push_back(entity);
    }

    logger.info("Updated heart UI: %d/%d hp", hp, GlobalPlayer::MAX_HP);
}

void HUDSystem::update_slots() {
    // Clear any existing slot entities
    for (const auto& entity : slot_entities) {
        registry.remove_all_components_of(entity);
    }
    slot_entities.clear();

    // Build 3 outer slot frames along the bottom center of the screen
    for (int i = 0; i < GlobalPlayer::NUM_HOTBAR_SLOTS; i++) {
        // Slot positions: left=432, center=512, right=592
        const float x = SLOT_CENTER_X + static_cast<float>(i - 1) * SLOT_SPACING;
        const vec2 position = vec2(x, SLOT_Y);

        auto entity = Entity();
        registry.sprites.insert(entity, SpriteHandler::create_sprite("frame_gold", LayerType::UI, Anchors::BOTTOM));
        registry.transforms.emplace(entity, position, 0.f, vec2(SLOT_SCALE));
        slot_entities.push_back(entity);
    }

    logger.info("Built %d hotbar slot frames", GlobalPlayer::NUM_HOTBAR_SLOTS);
}

void HUDSystem::update_highlight(int active_slot) {
    // Remove the old highlight entity if it exists
    if (highlight_active) {
        registry.remove_all_components_of(highlight_entity);
        highlight_active = false;
    }

    // Position matches the active outer slot
    const float x = SLOT_CENTER_X + static_cast<float>(active_slot - 1) * SLOT_SPACING;
    const vec2 position = vec2(x, SLOT_Y + HIGHLIGHT_Y_OFFSET);

    highlight_entity = Entity();
    registry.sprites.insert(highlight_entity,
                            SpriteHandler::create_sprite("frame_gold", LayerType::UI, Anchors::BOTTOM));
    registry.transforms.emplace(highlight_entity, position, 0.f, vec2(HIGHLIGHT_SCALE));
    highlight_active = true;

    logger.debug("Highlight moved to slot %d (x=%.0f)", active_slot, x);
}

std::string HUDSystem::get_system_name() {
    return "HUDSystem";
}

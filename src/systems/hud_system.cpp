#include "hud_system.hpp"

#include "core/ecs/item_definitions.hpp"
#include "core/utilities.hpp"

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
static constexpr float ITEM_SCALE = 8.f;  // item sprite scale inside slot (need to change this number after Blake)
static constexpr float ITEM_Y =
    20.f;  // item sprite y offset from bottom anchor (need to change this number after Blake)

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

    // --- Slot item update ---
    const int current_slots_size = static_cast<int>(g_player.equipable_slots.size());
    // logger.debug("equipable_slots size: %d, last: %d", current_slots_size, last_slots_size);
    if (current_slots_size != last_slots_size) {
        update_slot_items();
        last_slots_size = current_slots_size;
    }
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

    // logger.debug("Highlight moved to slot %d (x=%.0f)", active_slot, x);
}

void HUDSystem::update_slot_items() {
    // logger.debug("update_slot_items called, slots size: %d", static_cast<int>(g_player.equipable_slots.size()));

    // Clear existing item sprites
    for (const auto& entity : slot_item_entities) {
        registry.remove_all_components_of(entity);
    }
    slot_item_entities.clear();

    // Rebuild item sprites for each occupied slot
    const auto& slots = g_player.equipable_slots;
    for (int i = 0; i < static_cast<int>(slots.size()); i++) {
        const float x = SLOT_CENTER_X + static_cast<float>(i - 1) * SLOT_SPACING;
        const vec2 position = vec2(x, ITEM_Y);

        auto entity = Entity();
        registry.sprites.insert(
            entity,
            SpriteHandler::create_sprite("icons/" + to_snake_case(std::string(item_definitions[slots[i]].clean_name)),
                                         LayerType::UI, Anchors::BOTTOM));
        registry.transforms.emplace(entity, position, 0.f, vec2(ITEM_SCALE));
        slot_item_entities.push_back(entity);
    }

    logger.info("Updated hotbar item sprites (%d items)", static_cast<int>(slots.size()));
}

void HUDSystem::draw_time_hud() const {
    const WorldTime& world = TimeSystem::get_instance()->world;

    // Convert day_progress_ms (0.0 - 1.0) to HH:MM
    const float total_minutes = world.day_progress_ms * 24.f * 60.f;
    const int hours = static_cast<int>(total_minutes / 60.f) % 24;
    const int minutes = static_cast<int>(total_minutes) % 60;

    // Format strings
    char time_str[16];
    snprintf(time_str, sizeof(time_str), "%02d:%02d", hours, minutes);
    const std::string tide_str = tide_to_string(world.tide);
    const std::string day_str = "Day " + std::to_string(world.day);

    // Position time window at top right of the screen
    const float window_width = 160.f;
    const float window_height = 90.f;
    const auto screen_width = static_cast<float>(RenderSystem::get_instance()->get_window_width());
    const float padding = 10.f;
    ImGui::SetNextWindowPos(ImVec2(screen_width - window_width - padding, padding), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(window_width, window_height), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("TimeHUD", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove);

    ImGui::Text("%s", day_str.c_str());
    ImGui::Text("%s", time_str);
    ImGui::Text("Tide: %s", tide_str.c_str());

    ImGui::End();
}

std::string HUDSystem::tide_to_string(TideState tide) {
    switch (tide) {
        case TideState::LOW:
            return "Low";
        case TideState::INCREASING:
            return "Rising";
        case TideState::HIGH:
            return "High";
        case TideState::DECREASING:
            return "Falling";
        default:
            return "Unknown";
    }
}

// temporary helper for getting the dummy sprites of the tools
// TODO(Jeanette) need to change this after Blake finishes his sprites hunt
std::string HUDSystem::get_sprite_name(ItemType type) {
    switch (type) {
        case WOODEN_AXE:
            return "green_dead";
        case SHELL_SWORD:
            return "error";
        default:
            return "";
    }
}

std::string HUDSystem::get_system_name() {
    return "HUDSystem";
}

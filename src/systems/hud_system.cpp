#include "hud_system.hpp"

#include "../core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "player_control_system.hpp"
#include "render_system.hpp"
#include "time_system.hpp"

// Hotbar layout constants
static constexpr float SLOT_SPACING = 80.f;       // px between slots
static constexpr float SLOT_MARGIN_Y = 20.f;      // px from bottom
static constexpr float SLOT_SCALE = 20.f;         // outer frame scale
static constexpr float HIGHLIGHT_SCALE = 16.f;    // inner highlight frame scale
static constexpr float HIGHLIGHT_Y_OFFSET = 8.f;  // shift highlight up to center it
static constexpr float HEART_MARGIN = 20.f;       // px from top and left
static constexpr float HEART_SPACING = 25.f;      // px between hearts
static constexpr float HEART_SCALE = 3.f;         // heart scale
static constexpr float ITEM_SCALE = 8.f;      // item sprite scale inside slot (need to change this number after Blake)
static constexpr float ITEM_Y_OFFSET = 20.f;  // px from slot bottom

void HUDSystem::initialize(int a_priority) {
    last_hp = GlobalPlayer::STARTING_HP;
    last_active_slot = PlayerControlSystem::get_instance()->get_active_slot();

    // Initialize dimensions from RenderSystem
    window_width = RenderSystem::get_instance()->get_window_width();
    window_height = RenderSystem::get_instance()->get_window_height();

    update_hearts(GlobalPlayer::STARTING_HP);
    update_slots();
    update_highlight(last_active_slot);
    update_slot_items();

    resize_listener_id = on_resize.listen(this, &HUDSystem::on_window_resize);

    GameSystem::initialize(a_priority);
}

void HUDSystem::step(float /*dt*/) {
    // --- Heart update ---
    const int current_hp = g_player.health().hp;
    if (current_hp != last_hp) {
        update_hearts(current_hp);
        last_hp = current_hp;
    }

    // --- Highlight update ---
    const int current_active_slot = PlayerControlSystem::get_instance()->get_active_slot();
    if (current_active_slot != last_active_slot) {
        update_highlight(current_active_slot);
        last_active_slot = current_active_slot;
    }

    // --- Slot item update ---
    const int current_slots_size = static_cast<int>(g_player.equipable_slots.size());
    // logger.debug("equipable_slots size: %d, last: %d", current_slots_size, last_slots_size);
    if (current_slots_size != last_slots_size) {
        update_slot_items();
        last_slots_size = current_slots_size;
    }
}

void HUDSystem::on_window_resize(int width, int height) {
    logger.info("Window resized event received: %dx%d", width, height);
    window_width = width;
    window_height = height;

    // Reposition everything
    update_hearts(last_hp);
    update_slots();
    update_highlight(last_active_slot);
    update_slot_items();
}

void HUDSystem::update_hearts(int hp) {
    hp = std::clamp(hp, GlobalPlayer::MIN_HP, GlobalPlayer::MAX_HP);

    const auto screen_height = static_cast<float>(window_height);

    // 2 hp = 1 heart
    const int num_hearts = (GlobalPlayer::MAX_HP + 1) / 2;

    // Create heart entities if they don't exist
    if (heart_entities.empty()) {
        for (int i = 0; i < num_hearts; i++) {
            heart_entities.emplace_back();
        }
    }

    for (int i = 0; i < num_hearts; i++) {
        const auto& entity = heart_entities[i];
        const int hp_index = i * 2;
        std::string sprite_name;

        if (hp >= hp_index + 2) {
            sprite_name = "character/heart_full";
        } else if (hp >= hp_index + 1) {
            sprite_name = "character/heart_half";
        } else {
            sprite_name = "character/heart_empty";
        }

        // Update or insert sprite
        if (registry.sprites.has(entity)) {
            SpriteHandler::set_texture_of_sprite(registry.sprites.get(entity), sprite_name);
        } else {
            registry.sprites.insert(entity,
                                    SpriteHandler::create_sprite(sprite_name, LayerType::UI, Anchors::TOP_LEFT));
        }

        const vec2 position =
            vec2(HEART_MARGIN + static_cast<float>(i) * (HEART_SPACING * 2.f), screen_height - HEART_MARGIN);

        // Update or insert transform
        if (registry.transforms.has(entity)) {
            auto& transform = registry.transforms.get(entity);
            transform.position = position;
            transform.scale = vec2(HEART_SCALE);
        } else {
            registry.transforms.emplace(entity, position, 0.f, vec2(HEART_SCALE));
        }
    }

    logger.debug("Updated heart UI: %d/%d hp", hp, GlobalPlayer::MAX_HP);
}

void HUDSystem::update_slots() {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(GlobalPlayer::NUM_HOTBAR_SLOTS) - 1.f) / 2.f;

    // Clear and rebuild if needed
    if (slot_entities.empty()) {
        for (int i = 0; i < GlobalPlayer::NUM_HOTBAR_SLOTS; i++) {
            slot_entities.emplace_back();
        }
    }

    for (int i = 0; i < GlobalPlayer::NUM_HOTBAR_SLOTS; i++) {
        const auto& entity = slot_entities[i];
        const float x = slot_center_x + (static_cast<float>(i) - center_offset) * SLOT_SPACING;
        const vec2 position = vec2(x, SLOT_MARGIN_Y);

        if (!registry.sprites.has(entity)) {
            registry.sprites.insert(entity, SpriteHandler::create_sprite("frame_gold", LayerType::UI, Anchors::BOTTOM));
        }

        if (registry.transforms.has(entity)) {
            auto& transform = registry.transforms.get(entity);
            transform.position = position;
            transform.scale = vec2(SLOT_SCALE);
        } else {
            registry.transforms.emplace(entity, position, 0.f, vec2(SLOT_SCALE));
        }
    }

    logger.debug("Positioned %d hotbar slot frames", GlobalPlayer::NUM_HOTBAR_SLOTS);
}

void HUDSystem::update_highlight(int active_slot) {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(GlobalPlayer::NUM_HOTBAR_SLOTS) - 1.f) / 2.f;

    // Position matches the active outer slot
    const float x = slot_center_x + (static_cast<float>(active_slot) - center_offset) * SLOT_SPACING;
    const vec2 position = vec2(x, SLOT_MARGIN_Y + HIGHLIGHT_Y_OFFSET);

    if (!highlight_active) {
        highlight_entity = Entity();
        registry.sprites.insert(highlight_entity,
                                SpriteHandler::create_sprite("frame_gold", LayerType::UI, Anchors::BOTTOM));
        registry.transforms.emplace(highlight_entity, position, 0.f, vec2(HIGHLIGHT_SCALE));
        highlight_active = true;
    } else {
        auto& transform = registry.transforms.get(highlight_entity);
        transform.position = position;
    }

    // logger.debug("Highlight moved to slot %d (x=%.0f)", active_slot, x);
}

void HUDSystem::update_slot_items() {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(GlobalPlayer::NUM_HOTBAR_SLOTS) - 1.f) / 2.f;

    // Clear existing item sprites
    for (const auto& entity : slot_item_entities) {
        registry.remove_all_components_of(entity);
    }
    slot_item_entities.clear();

    // Rebuild item sprites for each occupied slot
    const auto& slots = g_player.equipable_slots;
    for (int i = 0; i < static_cast<int>(slots.size()); i++) {
        const std::string sprite_name = get_sprite_name(slots[i]);
        if (sprite_name.empty()) {
            // No sprite mapped for this item yet, skip
            continue;
        }

        const float x = slot_center_x + (static_cast<float>(i) - center_offset) * SLOT_SPACING;
        const vec2 position = vec2(x, SLOT_MARGIN_Y + ITEM_Y_OFFSET);

        auto entity = Entity();
        registry.sprites.insert(
            entity,
            SpriteHandler::create_sprite("icons/" + to_snake_case(std::string(item_definitions[slots[i]].clean_name)),
                                         LayerType::UI, Anchors::BOTTOM));
        registry.transforms.emplace(entity, position, 0.f, vec2(ITEM_SCALE));
        slot_item_entities.push_back(entity);
    }

    logger.debug("Updated hotbar item sprites (%d items)", static_cast<int>(slots.size()));
}

void HUDSystem::draw_time_hud() const {
    const auto& time_system = TimeSystem::get_instance();
    const WorldTime& world = time_system->world;

    // Convert day_progress_ms (0.0 - 1.0) to HH:MM
    const float total_minutes = world.day_progress_ms * 24.f * 60.f;
    const int hours = static_cast<int>(total_minutes / 60.f) % 24;
    const int minutes = static_cast<int>(total_minutes) % 60;

    // Format strings
    char time_str[16];
    snprintf(time_str, sizeof(time_str), "%02d:%02d", hours, minutes);
    const std::string tide_str = time_system->tide_to_string();
    const std::string day_str = "Day " + std::to_string(world.day);

    // Position time window at top right of the screen
    constexpr float window_width_hud = 160.f;
    constexpr float window_height_hud = 90.f;
    const auto screen_width = static_cast<float>(window_width);
    constexpr float padding = 10.f;
    ImGui::SetNextWindowPos(ImVec2(screen_width - window_width_hud - padding, padding), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(window_width_hud, window_height_hud), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("TimeHUD", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove);

    ImGui::Text("%s", day_str.c_str());
    ImGui::Text("%s", time_str);
    ImGui::Text("Tide: %s", tide_str.c_str());

    ImGui::End();
}

// temporary helper for getting the dummy sprites of the tools
// TODO(Jeanette) need to change this after Blake finishes his sprites hunt
std::string HUDSystem::get_sprite_name(const ItemType type) {
    switch (type) {
        case WOODEN_AXE:
            return "green_dead";
        case SHELL_SWORD:
            return "error";
        default:
            return "";
    }
}

HUDSystem::~HUDSystem() {
    if (resize_listener_id != -1) {
        on_resize.remove(resize_listener_id);
    }
}

std::string HUDSystem::get_system_name() {
    return "HUDSystem";
}

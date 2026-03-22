#include "hud_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "player_control_system.hpp"
#include "render/sprite_handler.hpp"
#include "render_system.hpp"
#include "time_system.hpp"

// Hotbar layout constants
namespace {
constexpr float SLOT_SPACING = 85.f;       // px between slots
constexpr float SLOT_MARGIN_Y = 10.f;      // px from bottom
constexpr float SLOT_SCALE = 5.5f;         // outer frame scale
constexpr float HIGHLIGHT_SCALE = 4.75f;   // inner highlight frame scale
constexpr float HIGHLIGHT_Y_OFFSET = 6.f;  // shift highlight up to center it
constexpr float HEART_Y = 0.f;             // px NOT from bottom!
constexpr float HEART_SPACING = 25.f;      // px between hearts
constexpr float HEART_SCALE = 3.f;         // heart scale
constexpr float HUNGER_Y = 45.f;           // px NOT from bottom!
constexpr float HUNGER_SPACING = 25.f;     // px between hunger
constexpr float HUNGER_SCALE = 3.f;        // hunger scale
constexpr float THIRST_Y = 75.f;           // px NOT from bottom!
constexpr float THIRST_SPACING = 25.f;     // px between thrist
constexpr float THIRST_SCALE = 3.f;        // thirst scale
constexpr float ITEM_SCALE = 4.f;          // item sprite scale inside slot (need to change this number after Blake)
constexpr float ITEM_Y_OFFSET = 12.f;      // px from slot bottom
}  // namespace

void HUDSystem::initialize(int a_priority) {
    last_hp = GlobalPlayer::STARTING_HP;
    last_hunger = GlobalPlayer::MAX_HUNGER;
    last_thirst = GlobalPlayer::MAX_THIRST;
    last_active_slot = PlayerControlSystem::get_instance()->get_active_slot();

    // Initialize dimensions from RenderSystem
    window_width = RenderSystem::get_instance()->get_window_width();
    window_height = RenderSystem::get_instance()->get_window_height();

    update_hearts(GlobalPlayer::STARTING_HP);
    update_hunger(GlobalPlayer::MAX_HUNGER);
    update_thirst(GlobalPlayer::MAX_THIRST);
    update_highlight(last_active_slot);
    update_slots();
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

    // --- Hunger update ---
    const int current_hunger = g_player.vitals().hunger;
    if (current_hunger != last_hunger) {
        update_hunger(current_hunger);
        last_hunger = current_hunger;
    }

    // --- Thirst update ---
    const int current_thirst = g_player.vitals().thirst;
    if (current_thirst != last_thirst) {
        update_thirst(current_thirst);
        last_thirst = current_thirst;
    }

    // --- Highlight update ---
    const int current_active_slot = PlayerControlSystem::get_instance()->get_active_slot();
    if (current_active_slot != last_active_slot) {
        update_highlight(current_active_slot);
        last_active_slot = current_active_slot;
    }

    // --- Hotbar slot count update ---
    if (g_player.num_hotbar_slots != last_num_hotbar_slots) {
        // Clear old slot entities and rebuild
        for (const auto& entity : slot_entities) {
            registry.remove_all_components_of(entity);
        }
        slot_entities.clear();
        if (highlight_active) {
            registry.remove_all_components_of(highlight_entity);
        }
        highlight_active = false;
        update_slots();
        update_slot_items();

        last_num_hotbar_slots = g_player.num_hotbar_slots;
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
    update_hunger(last_hunger);
    update_thirst(last_thirst);
    update_highlight(last_active_slot);
    update_slots();
    update_slot_items();
}

void HUDSystem::update_entities(int current, int max, const std::string& resource_name, float x_pos, float y_pos,
                                int spacing, int scale, std::vector<Entity>& entities, bool centered, bool from_bottom,
                                bool from_right) {
    const auto screen_height = static_cast<float>(window_height);

    // One vital icon represents 2 points
    const int total_display = (max + 1) / 2;

    // Create entities if they don't exist
    if (entities.empty()) {
        for (size_t i = 0; i < static_cast<size_t>(total_display); i++) {
            entities.emplace_back();
        }
    }

    const float center_x = static_cast<float>(window_width) / 2.f;
    const float total_width = static_cast<float>(total_display - 1) * (static_cast<float>(spacing) * 2.f + 16.f) - 16.f;
    const float start_x = centered ? center_x - (total_width / 2.f) : x_pos;

    for (size_t i = 0; i < static_cast<size_t>(total_display); i++) {
        const auto& entity = entities[i];
        const size_t index = i * 2;
        std::string sprite_name;

        if (static_cast<size_t>(current) >= index + 2) {
            sprite_name = "ui/hud/" + resource_name + "_full";
        } else if (static_cast<size_t>(current) >= index + 1) {
            sprite_name = "ui/hud/" + resource_name + "_half";
        } else {
            sprite_name = "ui/hud/" + resource_name + "_empty";
        }

        // Update or insert sprite
        if (registry.sprites.has(entity)) {
            SpriteHandler::set_texture_of_sprite(registry.sprites.get(entity), sprite_name);
        } else {
            registry.sprites.insert(entity,
                                    SpriteHandler::create_sprite(sprite_name, LayerType::UI, Anchors::TOP_LEFT));
        }

        const float y_coord = from_bottom ? y_pos : screen_height - y_pos;
        const float offset_x = static_cast<float>(i) * (static_cast<float>(spacing) * 2.f);
        const float x_coord = from_right ? static_cast<float>(window_width) - (start_x + offset_x) : start_x + offset_x;

        const vec2 position = vec2(x_coord, y_coord);

        // Update or insert transform
        if (registry.transforms.has(entity)) {
            auto& transform = registry.transforms.get(entity);
            transform.position = position;
            transform.scale = vec2(static_cast<float>(scale));
        } else {
            registry.transforms.emplace(entity, position, 0.f, vec2(static_cast<float>(scale)));
        }
    }
}

void HUDSystem::update_hearts(int hp) {
    hp = std::clamp(hp, 0, GlobalPlayer::MAX_HP);

    update_entities(hp, GlobalPlayer::MAX_HP, "heart", 0.f, HEART_Y, HEART_SPACING, HEART_SCALE, heart_entities, false,
                    false);

    logger.debug("Updated heart UI: %d/%d hp", hp, GlobalPlayer::MAX_HP);
}

void HUDSystem::update_hunger(int hunger) {
    hunger = std::clamp(hunger, 0, GlobalPlayer::MAX_HUNGER);

    update_entities(hunger, GlobalPlayer::MAX_HUNGER, "hunger", 0.f, HUNGER_Y, HUNGER_SPACING, HUNGER_SCALE,
                    hunger_entities, false, false);

    logger.debug("Updated hunger UI: %d/%d", hunger, GlobalPlayer::MAX_HUNGER);
}

void HUDSystem::update_thirst(int thirst) {
    thirst = std::clamp(thirst, 0, GlobalPlayer::MAX_THIRST);

    update_entities(thirst, GlobalPlayer::MAX_THIRST, "thirst", 0.f, THIRST_Y, THIRST_SPACING, THIRST_SCALE,
                    thirst_entities, false, false);

    logger.debug("Updated thirst UI: %d/%d", thirst, GlobalPlayer::MAX_THIRST);
}

void HUDSystem::update_slots() {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(g_player.num_hotbar_slots) - 1.f) / 2.f;

    // Clear and rebuild if needed
    if (slot_entities.empty()) {
        for (int i = 0; i < g_player.num_hotbar_slots; i++) {
            slot_entities.emplace_back();
        }
    }

    for (int i = 0; i < g_player.num_hotbar_slots; i++) {
        const auto& entity = slot_entities[i];
        const float x = slot_center_x + (static_cast<float>(i) - center_offset) * SLOT_SPACING;
        const vec2 position = vec2(x, SLOT_MARGIN_Y);

        if (!registry.sprites.has(entity)) {
            registry.sprites.insert(entity,
                                    SpriteHandler::create_sprite("ui/wood_frame", LayerType::UI, Anchors::BOTTOM));
        }

        if (registry.transforms.has(entity)) {
            auto& transform = registry.transforms.get(entity);
            transform.position = position;
            transform.scale = vec2(SLOT_SCALE);
        } else {
            registry.transforms.emplace(entity, position, 0.f, vec2(SLOT_SCALE));
        }
    }

    logger.debug("Positioned %d hotbar slot frames", g_player.num_hotbar_slots);
}

void HUDSystem::update_highlight(int active_slot) {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(g_player.num_hotbar_slots) - 1.f) / 2.f;

    // Position matches the active outer slot
    const float x = slot_center_x + (static_cast<float>(active_slot) - center_offset) * SLOT_SPACING;
    const vec2 position = vec2(x, SLOT_MARGIN_Y + HIGHLIGHT_Y_OFFSET);

    // Re-stamp item sprites on top of the highlight every time highlight changes
    update_slot_items();

    // Highlight only updates when the player is changing it
    if (!highlight_active) {
        highlight_entity = Entity();
        registry.sprites.insert(highlight_entity,
                                SpriteHandler::create_sprite("ui/wood_highlight", LayerType::UI, Anchors::BOTTOM));
        registry.transforms.emplace(highlight_entity, position, 0.f, vec2(HIGHLIGHT_SCALE));
        highlight_active = true;
    } else {
        auto& transform = registry.transforms.get(highlight_entity);
        transform.position = position;
    }

    // Re-stamp item sprites on top of the highlight every time highlight changes
    update_slot_items();

    // logger.debug("Highlight moved to slot %d (x=%.0f)", active_slot, x);
}

void HUDSystem::update_slot_items() {
    const float slot_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(g_player.num_hotbar_slots) - 1.f) / 2.f;

    // Clear existing item sprites
    for (const auto& entity : slot_item_entities) {
        registry.remove_all_components_of(entity);
    }
    slot_item_entities.clear();

    // Rebuild item sprites for each occupied slot
    const auto& slots = g_player.equipable_slots;
    for (int i = 0; i < static_cast<int>(slots.size()); i++) {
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
    const WorldTime& world = Game::get_instance()->world;

    // Convert day_progress_ms (0.0 - 1.0) to HH:MM
    const float total_minutes = world.day_progress_ms * 24.f * 60.f;
    const int hours = static_cast<int>(total_minutes / 60.f) % 24;
    const int minutes = static_cast<int>(total_minutes) % 60;

    // Format strings
    char time_str[16];
    snprintf(time_str, sizeof(time_str), "%02d:%02d", hours, minutes);
    const std::string tide_str = TimeSystem::get_instance()->tide_to_string();
    const std::string day_str = "Day " + std::to_string(world.day);

    // Position time window at top right of the screen
    constexpr float window_width_hud = 160.f;
    constexpr float window_height_hud = 110.f;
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
    ImGui::Text("%.0f, %.0f", g_player.transform().position.x, g_player.transform().position.y);

    ImGui::End();
}

// adjusting the transparency of the hud
void HUDSystem::set_visible(bool visible) {
    const float alpha = visible ? 1.f : 0.f;
    auto set_alpha = [&](const Entity& e) {
        if (registry.sprites.has(e)) {
            // use tween to control alpha
            if (registry.tweens.has(e)) {
                registry.tweens.remove(e);
            }
            registry.tweens.insert(
                e, Tween(false, {Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, alpha)),
                                 Keyframe(99999.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, alpha))}));
        }
    };

    for (const auto& e : heart_entities) {
        set_alpha(e);
    }
    for (const auto& e : hunger_entities) {
        set_alpha(e);
    }
    for (const auto& e : thirst_entities) {
        set_alpha(e);
    }
    for (const auto& e : slot_entities) {
        set_alpha(e);
    }
    for (const auto& e : slot_item_entities) {
        set_alpha(e);
    }
    if (highlight_active) {
        set_alpha(highlight_entity);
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

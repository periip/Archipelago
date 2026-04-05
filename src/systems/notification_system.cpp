#include "notification_system.hpp"

#include <unordered_map>

#include "../../ext/imgui/imgui.h"
#include "core/ecs/registry.hpp"
#include "core/utilities.hpp"
#include "render/texture.hpp"
#include "render_system.hpp"

namespace {
const ImVec2& get_cached_text_size(const std::string& text) {
    static std::unordered_map<std::string, ImVec2> cache;
    auto it = cache.find(text);
    if (it != cache.end()) {
        return it->second;
    }

    const auto [inserted_it, _] = cache.emplace(text, ImGui::CalcTextSize(text.c_str()));
    return inserted_it->second;
}

const std::string& get_cached_icon_name(const std::string& texture_name) {
    static std::unordered_map<std::string, std::string> cache;
    auto it = cache.find(texture_name);
    if (it != cache.end()) {
        return it->second;
    }

    const auto [inserted_it, _] = cache.emplace(texture_name, "items/" + to_snake_case(texture_name));
    return inserted_it->second;
}
}  // namespace

void NotificationSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

bool NotificationSystem::compare_notifications(Entity a, Entity b) {
    return a < b;
}

void NotificationSystem::step(float dt) {
    int active_notifications = 0;
    registry.notifications.sort(compare_notifications);  // enforce order in case of insertions
    std::vector<Entity> clear_list;
    registry.notifications.for_each([&](const Entity& entity, Notification& notification) {
        // Update durations
        if (active_notifications == MAX_ACTIVE_NOTIFICATIONS) {
            return;
        }

        if (notification.display_duration > 0) {
            notification.display_duration -= dt;
            return;
        }

        notification.fade_duration -= dt;
        active_notifications++;
        if (notification.fade_duration <= 0) {
            active_notifications--;
            clear_list.push_back(entity);
        }
    });

    for (const Entity& entity : clear_list) {
        registry.remove_all_components_of(entity);
    }
    registry.notifications.sort(compare_notifications);  // enforce order after removals
}

void NotificationSystem::reset_cursor_y() {
    ImGui::SetCursorPosY(0);
}

void NotificationSystem::center_relative_vertical(float space_height, float content_height) {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (space_height - content_height) / 2);
}

void NotificationSystem::center_remaining_horizontal(float width) {
    const float avail_x = ImGui::GetContentRegionAvail().x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail_x - width) / 2);
}

void NotificationSystem::draw_notifications() {
    RenderSystem* renderer = RenderSystem::get_instance();

    const int height = renderer->get_window_height();
    const float notification_height = 50;
    const float notification_width_margin = 30.f;
    const float initial_transparency = 0.7f;
    const float image_height = 50;
    const float image_width = 50;

    int index = min(static_cast<int>(registry.notifications.size()), MAX_ACTIVE_NOTIFICATIONS);
    registry.notifications.for_each([&](const Entity& entity, Notification& notification) {
        if (index == 0) {
            return;
        }

        // Set up window
        const float transparency =
            (notification.display_duration < 0 ? notification.fade_duration / NOTIFICATION_FADE_DURATION : 1) *
            initial_transparency;
        // notification_width is dynamic
        const ImVec2& text_size = get_cached_text_size(notification.text);
        const float notification_width = image_width + text_size.x + notification_width_margin;
        ImGui::SetNextWindowPos(ImVec2(0, static_cast<float>(height) - notification_height * static_cast<float>(index)),
                                ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(notification_width, notification_height), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(transparency);
        ImGui::PushID(static_cast<int>(entity.id()));
        ImGui::Begin("Notification", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs);
        const ImVec4 transparent_color = ImVec4(1, 1, 1, transparency);

        // Draw image
        const std::string& icon_name = get_cached_icon_name(notification.texture_name);
        const Texture& final_texture = Texture::get_texture_with_fallback(icon_name);
        auto uv = final_texture.ui_texcoords();
        reset_cursor_y();
        center_relative_vertical(notification_height, image_height * 0.8f);
        ImGui::Image(final_texture.get_id(), ImVec2(image_width * 0.8f, image_height * 0.8f), ImVec2(uv.x, uv.y),
                     ImVec2(uv.z, uv.w), transparent_color, ImVec4(0, 0, 0, 0));
        ImGui::SameLine();

        // Draw text
        reset_cursor_y();
        ImGui::PushStyleColor(ImGuiCol_Text, transparent_color);
        center_relative_vertical(notification_height, text_size.y);
        center_remaining_horizontal(text_size.x);
        ImGui::Text("%s", notification.text.c_str());
        ImGui::PopStyleColor();

        ImGui::End();
        ImGui::PopID();
        index--;
    });
}

std::string NotificationSystem::get_system_name() {
    return "NotificationSystem";
}

void NotificationSystem::create_notification(const std::string& text) {
    create_notification(text, text);
}

void NotificationSystem::create_notification(const std::string& text, const std::string& texture_name) {
    auto notification_entity = Entity();
    registry.notifications.emplace(notification_entity, text, texture_name);
}

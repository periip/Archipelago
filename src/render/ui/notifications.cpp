#include "notifications.hpp"

#include <chrono>
#include <vector>

#include "../../ext/imgui/imgui.h"

struct Notification {
    std::string title;
    std::string text;
    float duration;  // Duration in seconds
    std::chrono::steady_clock::time_point start_time;
};

std::vector<Notification> notifications;

// Function to show notifications
void ShowNotification(const std::string& title, const std::string& text, int duration_ms) {
    Notification notification;
    notification.title = title;
    notification.text = text;
    notification.duration = duration_ms / 1000.0f;  // Convert milliseconds to seconds
    notification.start_time = std::chrono::steady_clock::now();
    notifications.push_back(notification);
}

// Function to render notifications
void RenderNotifications() {
    ImGui::SetNextWindowPos(ImVec2(500, 500), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(240, 80), ImGuiCond_Always);

    for (int i = 0; i < notifications.size();) {
        Notification& notification = notifications[i];
        float elapsed =
            std::chrono::duration<float>(std::chrono::steady_clock::now() - notification.start_time).count();

        if (elapsed > notification.duration) {
            notifications.erase(notifications.begin() + i);
        } else {
            ImGui::Begin("Notification", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize);
            ImGui::Text(notification.title.c_str());
            ImGui::Separator();
            ImGui::TextWrapped(notification.text.c_str());
            ImGui::End();
            ++i;
        }
    }
}

#pragma once
#include <string>
#include <vector>

struct Notification;

extern std::vector<Notification> notifications;

void ShowNotification(const std::string&, const std::string&, int);
void RenderNotifications();

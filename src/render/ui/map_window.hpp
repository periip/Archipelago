#pragma once

#include <imgui.h>

#include "base_window.hpp"

class MapWindow final : public BaseWindow {
    ImTextureID map_id = 0;
    ImVec2 map_size;

    void draw_contents() override;

public:
    void initialize() override;
    void draw() override;
};

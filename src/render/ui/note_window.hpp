#pragma once

#include <imgui.h>

#include "base_window.hpp"

class NoteWindow final : public BaseWindow {
    ImTextureID note_id = 0;
    ImVec2 note_size;

    void draw_contents() override;
    [[nodiscard]] ImGuiWindowFlags get_window_flags() const override;
    void toggle_open() override;

public:
    void initialize() override;
    void draw() override;
};

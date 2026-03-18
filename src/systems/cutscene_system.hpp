#pragma once

#include <string>

#include "core/ecs/cutscene_definitions.hpp"
#include "core/ecs/entity.hpp"
#include "game_system.hpp"

class CutsceneSystem final : public GameSystem<CutsceneSystem> {
    friend class Singleton<CutsceneSystem>;
    // Current cutscene state
    std::string current_cutscene_name;
    int current_panel_index = 0;
    float panel_timer_ms = 0.f;
    float fade_timer_ms = 0.f;
    std::string last_music_id;

    enum class Phase { FADE_IN, DISPLAY, FADE_OUT };
    Phase phase = Phase::FADE_IN;

    // ECS entities owned by the cutscene
    Entity bg_entity;
    Entity image_entity;
    Entity subtitle_entity;

    // Event listener IDs
    int key_listener_id = -1;
    int resize_listener_id = -1;

    CutsceneSystem() = default;
    // creates the three ECS entities for the current panel: background, story image, optional text
    void spawn_panel_entities(const CutscenePanelDefinition& panel);
    void destroy_panel_entities();
    void update_image_transform();
    void advance_panel();
    void apply_fade_in(const CutscenePanelDefinition& panel);
    void apply_fade_out(const CutscenePanelDefinition& panel);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
    ~CutsceneSystem() override;

    // public entry point called externally to start a cutscene
    void play(const std::string& cutscene_name);
    void stop();

    // listens for Space bar press to skip the cutscene
    void on_key(int key, int scancode, int action, int mods);
    void on_resize(int width, int height);
};

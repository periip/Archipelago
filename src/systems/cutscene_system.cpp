#include "cutscene_system.hpp"

#include <iostream>

#include "core/ecs/cutscene_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/game.hpp"
#include "core/sound_engine.hpp"
#include "hud_system.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "render_system.hpp"

void CutsceneSystem::initialize(int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &CutsceneSystem::on_key);
    resize_listener_id = ::on_resize.listen(this, &CutsceneSystem::on_resize);

    set_paused(false);  // always steps so we can check state ourselves

    GameSystem::initialize(a_priority);
}

CutsceneSystem::~CutsceneSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (resize_listener_id != -1) {
        ::on_resize.remove(resize_listener_id);
        resize_listener_id = -1;
    }
}

std::string CutsceneSystem::get_system_name() {
    return "CutsceneSystem";
}

// Public API
void CutsceneSystem::play(const std::string& cutscene_name) {
    if (cutscene_definitions.find(cutscene_name) == cutscene_definitions.end()) {
        logger.error("Cutscene '%s' not found in cutscene_definitions", cutscene_name.c_str());
        return;
    }

    CutsceneDefinition& def = cutscene_definitions[cutscene_name];
    if (def.finished) {
        logger.info("Cutscene '%s' already finished, skipping", cutscene_name.c_str());
        return;
    }

    if (def.panels.empty()) {
        logger.warn("Cutscene '%s' has no panels, skipping", cutscene_name.c_str());
        return;
    }

    // resets all timers and indices to prepare for this cutscene
    current_cutscene_name = cutscene_name;
    current_panel_index = 0;
    panel_timer_ms = 0.f;
    fade_timer_ms = 0.f;
    last_music_id = "";

    HUDSystem::get_instance()->set_visible(false);
    Game::get_instance()->state = Game::State::CUTSCENE;

    // Black background: created once for entire cutscene
    bg_entity = Entity();
    registry.sprites.insert(bg_entity,
                            SpriteHandler::create_sprite("white_pixel", LayerType::UI, Anchors::BOTTOM_LEFT));
    const int w = RenderSystem::get_instance()->get_window_width();
    const int h = RenderSystem::get_instance()->get_window_height();
    registry.transforms.emplace(bg_entity, vec2(0.f, 0.f), 0.f, vec2(static_cast<float>(w), static_cast<float>(h)));
    registry.tweens.insert(bg_entity,
                           Tween(false, {Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(0.f, 0.f, 0.f, 1.f)),
                                         Keyframe(99999.f, vec2(0.f), 0.f, vec2(1.f), vec4(0.f, 0.f, 0.f, 1.f))}));
    registry.cutscene_entities.emplace(bg_entity);

    // Text hint for skipping the cutscene
    skip_hint_entity = Entity();
    Text hint_text;
    hint_text.layer = LayerType::UI;
    hint_text.color = vec4(1.f, 1.f, 1.f, 0.6f);  // slightly transparent white
    hint_text.font_name = "Antonio-Bold";
    hint_text.data = "Press SPACE to skip the whole cutscene";
    registry.texts.insert(skip_hint_entity, hint_text);
    registry.transforms.emplace(skip_hint_entity, vec2(0.f, 0.95f), 0.f, vec2(0.5f));
    registry.cutscene_entities.emplace(skip_hint_entity);

    // play panels
    const auto& first_panel = def.panels[0];
    phase = first_panel.fade_transition ? Phase::FADE_IN : Phase::DISPLAY;
    spawn_panel_entities(first_panel);

    logger.info("Playing cutscene '%s'", cutscene_name.c_str());
}

void CutsceneSystem::reset() {
    // Reset all internal state
    current_cutscene_name = "";
    current_panel_index = 0;
    panel_timer_ms = 0.f;
    fade_timer_ms = 0.f;
    last_music_id = "";
    phase = Phase::FADE_IN;
}

// stops the cutscene and cleans up everything
void CutsceneSystem::stop() {
    registry.remove_all_components_of(skip_hint_entity);
    skip_hint_entity = Entity(0);
    registry.remove_all_components_of(bg_entity);
    bg_entity = Entity(0);
    destroy_panel_entities();
    SoundEngine::get_instance()->stop_music();
    last_music_id = "";

    // Mark as cutscene finished
    if (cutscene_definitions.find(current_cutscene_name) != cutscene_definitions.end()) {
        cutscene_definitions[current_cutscene_name].finished = true;
    }

    // proceed to play game with correct music
    const std::string& music_id = cutscene_definitions[current_cutscene_name].on_complete_music_id;
    const float music_volume = cutscene_definitions[current_cutscene_name].on_complete_music_volume;
    if (!music_id.empty()) {
        SoundEngine::get_instance()->play_music(music_id);
        SoundEngine::get_instance()->set_music_volume(music_volume);
    }

    current_cutscene_name = "";
    current_panel_index = 0;
    panel_timer_ms = 0.f;
    fade_timer_ms = 0.f;

    Game::get_instance()->state = Game::State::PLAYING;
    HUDSystem::get_instance()->set_visible(true);
    logger.info("Cutscene stopped, returning to PLAYING with corresponding music");
}

void CutsceneSystem::step(float dt) {
    if (Game::get_instance()->state != Game::State::CUTSCENE) {
        return;
    }

    // Always keep image fitted to current window size
    update_image_transform();

    if (cutscene_definitions.find(current_cutscene_name) == cutscene_definitions.end()) {
        return;
    }

    const CutsceneDefinition& def = cutscene_definitions[current_cutscene_name];
    if (current_panel_index >= static_cast<int>(def.panels.size())) {
        return;
    }

    const CutscenePanelDefinition& panel = def.panels[current_panel_index];
    // drives the phase state machine
    if (phase == Phase::FADE_IN) {
        fade_timer_ms += dt;
        const float alpha = glm::clamp(fade_timer_ms / panel.fade_duration_ms, 0.f, 1.f);
        // the text fades in faster than the image...
        const float subtitle_alpha = glm::clamp((fade_timer_ms - 300.f) / panel.fade_duration_ms, 0.f, 1.f);
        if (registry.tweens.has(image_entity)) {
            registry.tweens.get(image_entity).curr_state.color = vec4(1.f, 1.f, 1.f, alpha);
        }
        if (registry.tweens.has(subtitle_entity)) {
            registry.tweens.get(subtitle_entity).curr_state.color = vec4(1.f, 1.f, 1.f, subtitle_alpha);
        }
        if (fade_timer_ms >= panel.fade_duration_ms) {
            phase = Phase::DISPLAY;
            fade_timer_ms = 0.f;
        }
    } else if (phase == Phase::DISPLAY) {
        if (registry.tweens.has(image_entity)) {
            registry.tweens.get(image_entity).curr_state.color = vec4(1.f, 1.f, 1.f, 1.f);
        }
        if (registry.tweens.has(subtitle_entity)) {
            registry.tweens.get(subtitle_entity).curr_state.color = vec4(1.f, 1.f, 1.f, 1.f);
        }

        panel_timer_ms += dt;
        if (panel_timer_ms >= panel.duration_ms) {
            panel_timer_ms = 0.f;
            if (panel.fade_transition) {
                phase = Phase::FADE_OUT;
                fade_timer_ms = 0.f;
            } else {
                advance_panel();
            }
        }
    } else if (phase == Phase::FADE_OUT) {
        fade_timer_ms += dt;
        const float alpha = glm::clamp(1.f - (fade_timer_ms / panel.fade_duration_ms), 0.f, 1.f);
        // the text fades out slower than the image...
        const float subtitle_alpha = glm::clamp(1.f - ((fade_timer_ms + 100.f) / panel.fade_duration_ms), 0.f, 1.f);
        if (registry.tweens.has(image_entity)) {
            registry.tweens.get(image_entity).curr_state.color = vec4(1.f, 1.f, 1.f, alpha);
        }
        if (registry.tweens.has(subtitle_entity)) {
            registry.tweens.get(subtitle_entity).curr_state.color = vec4(1.f, 1.f, 1.f, subtitle_alpha);
        }
        if (fade_timer_ms >= panel.fade_duration_ms) {
            fade_timer_ms = 0.f;
            advance_panel();
        }
    }
}

// Panel entity management
void CutsceneSystem::spawn_panel_entities(const CutscenePanelDefinition& panel) {
    // Story image
    image_entity = Entity();
    if (!panel.image_id.empty()) {
        registry.sprites.insert(image_entity,
                                SpriteHandler::create_sprite(panel.image_id, LayerType::UI, Anchors::CENTER));
        registry.transforms.emplace(image_entity, vec2(0.f), 0.f, vec2(2.f));
        registry.tweens.insert(image_entity,
                               Tween(false, {Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, 0.f)),
                                             Keyframe(99999.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, 0.f))}));
        registry.cutscene_entities.emplace(image_entity);
        update_image_transform();  // fit to window
    }

    // Subtitle text (optional)
    subtitle_entity = Entity();
    if (!panel.subtitle.empty()) {
        Text text;
        text.layer = LayerType::UI;
        text.color = vec4(1.f, 1.f, 1.f, 1.f);  // white
        text.font_name = "Antonio-Bold";        // TODO(Leave)(Jeanette): maybe we need another storyful font?
        text.data = panel.subtitle;
        registry.texts.insert(subtitle_entity, text);
        registry.transforms.emplace(subtitle_entity, vec2(0.1f, 0.08f), 0.f, vec2(0.5f));
        registry.tweens.insert(subtitle_entity,
                               Tween(false, {Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, 0.f)),
                                             Keyframe(99999.f, vec2(0.f), 0.f, vec2(1.f), vec4(1.f, 1.f, 1.f, 0.f))}));
        registry.cutscene_entities.emplace(subtitle_entity);
    }

    // Start music if the panel has a music_id different from last_music_id
    if (!panel.music_id.empty() && panel.music_id != last_music_id) {
        SoundEngine::get_instance()->play_music(panel.music_id, panel.music_loop ? -1 : 0);
        SoundEngine::get_instance()->set_music_volume(panel.music_volume);
        last_music_id = panel.music_id;
    }
}

void CutsceneSystem::destroy_panel_entities() {
    registry.remove_all_components_of(image_entity);
    registry.remove_all_components_of(subtitle_entity);
    image_entity = Entity(0);
    subtitle_entity = Entity(0);
}

// recomputes the story image's Transform.scale to fit centered within the current window size
// while preserving the image's aspect ratio (called on spawn and whenever a resize event fires)
void CutsceneSystem::update_image_transform() {
    if (!registry.transforms.has(image_entity) || !registry.sprites.has(image_entity)) {
        return;
    }

    const int w = RenderSystem::get_instance()->get_window_width();
    const int h = RenderSystem::get_instance()->get_window_height();

    const Texture& tex = registry.sprites.get(image_entity).texture;
    const ivec2 img_size = tex.get_img_size();
    if (img_size.x <= 0 || img_size.y <= 0) {
        return;
    }
    const float image_aspect = static_cast<float>(img_size.x) / static_cast<float>(img_size.y);
    // Fit image inside window preserving aspect ratio
    const float window_aspect = static_cast<float>(w) / static_cast<float>(h);

    float scale_x, scale_y;
    if (image_aspect > window_aspect) {
        // Image is wider than window: fit to width
        scale_x = static_cast<float>(w);
        scale_y = static_cast<float>(w) / image_aspect;
    } else {
        // Image is taller than window: fit to height
        scale_y = static_cast<float>(h);
        scale_x = static_cast<float>(h) * image_aspect;
    }

    // Divide by world-space texture size to get the correct transform scale
    const vec2 world_size = tex.get_size();
    auto& transform = registry.transforms.get(image_entity);
    transform.position = vec2(static_cast<float>(w) * 0.5f, static_cast<float>(h) * 0.5f);
    transform.scale = vec2(scale_x / world_size.x, scale_y / world_size.y);
}

void CutsceneSystem::advance_panel() {
    destroy_panel_entities();
    current_panel_index++;

    const CutsceneDefinition& def = cutscene_definitions[current_cutscene_name];
    if (current_panel_index >= static_cast<int>(def.panels.size())) {
        stop();
        return;
    }

    const CutscenePanelDefinition& next_panel = def.panels[current_panel_index];
    panel_timer_ms = 0.f;
    fade_timer_ms = 0.f;
    phase = next_panel.fade_transition ? Phase::FADE_IN : Phase::DISPLAY;
    spawn_panel_entities(next_panel);
}

// Event handlers
void CutsceneSystem::on_key(int key, int /*scancode*/, int action, int /*mods*/) {
    if (action != GLFW_PRESS) {
        return;
    }
    if (Game::get_instance()->state != Game::State::CUTSCENE) {
        return;
    }
    if (key == GLFW_KEY_SPACE) {
        logger.info("Cutscene skipped by player pressing space");
        stop();
    }
}

void CutsceneSystem::on_resize(int /*width*/, int /*height*/) {
    if (Game::get_instance()->state != Game::State::CUTSCENE) {
        return;
    }
    update_image_transform();

    // Reposition background to new window size
    if (registry.transforms.has(bg_entity)) {
        const int w = RenderSystem::get_instance()->get_window_width();
        const int h = RenderSystem::get_instance()->get_window_height();
        auto& t = registry.transforms.get(bg_entity);
        t.scale = vec2(static_cast<float>(w), static_cast<float>(h));
    }
    // Reposition subtitle to new window size
    if (registry.transforms.has(subtitle_entity)) {
        // const int w = RenderSystem::get_instance()->get_window_width();
        auto& t = registry.transforms.get(subtitle_entity);
        t.position.x = 0.1f;
    }
}

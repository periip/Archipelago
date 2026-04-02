#pragma once

#include <filesystem>
#include <glm/vec2.hpp>
#include <SDL.h>
#include <SDL_mixer.h>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "logger.hpp"
#include "singleton.hpp"

using glm::vec2;

class SoundEngine final : public Singleton<SoundEngine> {
    friend class Singleton<SoundEngine>;

    static constexpr int AUDIO_FREQUENCY = 44100;
    static constexpr int AUDIO_CHANNELS = 2;
    static constexpr int AUDIO_CHUNK_SIZE = 2048;
    static constexpr int MIXING_CHANNELS = 96;
    static constexpr float MIN_POSITIONAL_DISTANCE = 0.001f;
    static constexpr Uint8 EFFECT_MAX = 255;

    Logger logger;

    std::unordered_map<std::string, Mix_Music*> music_tracks{};
    std::unordered_map<std::string, Mix_Chunk*> sound_effects{};
    std::unordered_map<std::string, std::vector<std::string>> sound_groups{};

    bool initialized = false;
    bool owns_sdl_audio_subsystem = false;
    bool mix_init = false;
    // for smooth music transition
    std::string pending_track;
    int pending_fade_ms = 0;
    std::string current_music_track;

public:
    ~SoundEngine() override;

    /**
     * Initializes SDL, SDL_mix, and all sound files needed for the engine.
     * @return true if the initialization was successful
     */
    bool initialize();

    /**
     * Cleans up SDL, SDL_mix, and unloads sound files from memory
     */
    void shutdown();

    /**
     * Plays a sound effect
     * @param sound_id Asset id relative to assets/sounds without extension
     * @param volume The 0-1 normalized volume at which to play the sound
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound(std::string_view sound_id, float volume = 1.f, int loops = 0, int channel = -1);
    bool play_sound_random(std::string_view group_id, float volume = 1.f, int loops = 0, int channel = -1);

    /**
     * Plays a sound effect that is panned
     * @param sound_id Asset id relative to assets/sounds without extension
     * @param pan The left right pan of the audio (-1.f is pure left, 1.f is pure right)
     * @param volume The 0-1 normalized volume at which to play the sound
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound_panned(std::string_view sound_id, float pan, float volume = 1.f, int loops = 0, int channel = -1);
    bool play_sound_random_panned(std::string_view group_id, float pan, float volume = 1.f, int loops = 0,
                                  int channel = -1);

    /**
     * Plays a sound effect positionally relative to the player
     * @param sound_id Asset id relative to assets/sounds without extension
     * @param world_position The position of the sound in the world
     * @param max_distance The maximum distance where the sound is audible
     * @param volume The 0-1 normalized volume at which to play the sound
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound_positional(std::string_view sound_id, const vec2& world_position, float max_distance = 600.f,
                               float volume = 1.f, int loops = 0, int channel = -1);
    bool play_sound_random_positional(std::string_view group_id, const vec2& world_position, float max_distance = 600.f,
                                      float volume = 1.f, int loops = 0, int channel = -1);

    /**
     * Plays music
     * @param track_id Asset id relative to assets/music without extension
     * @param loops The number of times to loop it (loops forever by default)
     * @return true if the music played
     */
    bool play_music(std::string_view track_id, int loops = -1);

    void stop_music();
    void stop_all_sounds() const;
    void pause_music() const;
    void resume_music() const;

    /**
     * All volume methods use a normalized scale.
     * 0.f is silent, 1.f is max volume
     */
    void set_music_volume(float volume);
    void set_master_sound_volume(float volume) const;
    void set_sound_volume(std::string_view sound_id, float volume) const;

    /**
     * Crossfades from the currently playing music to a new track
     * @param track_id Asset id relative to assets/music without extension
     * @param fade_ms Total crossfade duration in milliseconds
     */
    void crossfade_music(std::string_view track_id, int fade_ms = 2000);

    /**
     * Must be called each frame to complete pending crossfade transitions
     */
    void update_music_transition();

    /**
     * @return The asset id of the currently playing (or pending) music track
     */
    const std::string& get_current_music_track() const;

private:
    SoundEngine() = default;

    bool load_sound_assets();
    bool load_music_file(const std::filesystem::path& root, const std::filesystem::path& file_path);
    bool load_sound_effect_file(const std::filesystem::path& root, const std::filesystem::path& file_path);
    int start_sound_playback(std::string_view sound_id, int loops, int channel);
    std::string pick_random_sound_id(std::string_view group_id);
    void index_sound_groups_for_id(const std::string& sound_id);

    void free_all_assets();
    bool reset_channel_spatialization(int channel);
    bool apply_channel_pan(int channel, float pan);
    static bool is_supported_audio_file(const std::filesystem::path& file_path);
    static std::string make_asset_id(const std::filesystem::path& root, const std::filesystem::path& file_path);
    static std::string normalize_group_id(std::string_view group_id);

    Uint8 to_effect_byte(float normalized_0_to_1) const;
    Uint8 to_volume_byte(float normalized_0_to_1) const;
    int denormalize(float normalized_0_to_1, int max) const;
    float music_volume = 0.06f;  // default volume
};

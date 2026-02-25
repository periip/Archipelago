#pragma once

#include <array>
#include <cstddef>
#include <SDL.h>
#include <SDL_mixer.h>
#include <string>

#include "common.hpp"
#include "singleton.hpp"

enum class MusicTrack {
    MAIN_THEME,
    CAVE_THEME,
    JUNGLE_THEME,
    OCEAN_THEME,
    UNDERWATER_THEME,
    NIGHT_THEME,
    LEGACY,
    COUNT,
};

enum class SoundEffect { HIT_1, HIT_2, COUNT };

class SoundEngine final : public Singleton<SoundEngine> {
    friend class Singleton<SoundEngine>;

    static constexpr int AUDIO_FREQUENCY = 44100;
    static constexpr int AUDIO_CHANNELS = 2;
    static constexpr int AUDIO_CHUNK_SIZE = 2048;
    static constexpr int MIXING_CHANNELS = 16;
    static constexpr float MIN_POSITIONAL_DISTANCE = 0.f;
    static constexpr Uint8 EFFECT_MAX = 255;

    Logger logger;

    std::array<Mix_Music*, static_cast<size_t>(MusicTrack::COUNT)> music_tracks{};
    std::array<Mix_Chunk*, static_cast<size_t>(SoundEffect::COUNT)> sound_effects{};
    std::array<std::string, static_cast<size_t>(MusicTrack::COUNT)> music_track_files{
        "main_theme.ogg",       "cave_theme.ogg",  "jungle_theme.ogg", "ocean_theme.ogg",
        "underwater_theme.ogg", "night_theme.ogg", "legacy.ogg"};
    std::array<std::string, static_cast<size_t>(SoundEffect::COUNT)> sound_effect_files{"hit_1.ogg", "hit_2.ogg"};

    bool initialized = false;
    bool owns_sdl_audio_subsystem = false;
    bool mix_init = false;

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
     * @param effect The SoundEffect to play
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound(SoundEffect effect, int loops = 0, int channel = -1);

    /**
     * Plays a sound effect that is panned
     * @param effect The SoundEffect to play
     * @param pan The left right pan of the audio (-1.f is pure left, 1.f is pure right)
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound_panned(SoundEffect effect, float pan, int loops = 0, int channel = -1);

    /**
     * Plays a sound effect positionally relative to the player
     * @param effect The SoundEffect to play
     * @param world_position The position of the sound in the world
     * @param max_distance The maximum distance where the sound is audible
     * @param loops The number of times to loop it (0 by default)
     * @param channel The channel to play in (finds an open channel by default)
     * @return true if the sound played
     */
    bool play_sound_positional(SoundEffect effect, const vec2& world_position, float max_distance = 600.f,
                               int loops = 0, int channel = -1);

    /**
     * Plays music
     * @param track The MusicTrack to play
     * @param loops The number of times to loop it (loops forever by default)
     * @return true if the music played
     */
    bool play_music(MusicTrack track, int loops = -1);

    void stop_music() const;
    void stop_all_sounds() const;
    void pause_music() const;
    void resume_music() const;

    /**
     * All volume methods use a normalized scale.
     * 0.f is silent, 1.f is max volume
     */
    void set_music_volume(float volume) const;
    void set_master_sound_volume(float volume) const;
    void set_sound_volume(SoundEffect effect, float volume) const;

private:
    SoundEngine() = default;

    bool load_sound_assets();

    bool load_music(MusicTrack track);
    bool load_sound_effect(SoundEffect effect);
    int start_sound_playback(SoundEffect effect, int loops, int channel);

    void free_music(MusicTrack track);
    void free_sound_effect(SoundEffect effect);
    void free_all_assets();
    bool reset_channel_spatialization(int channel);
    bool apply_channel_pan(int channel, float pan);

    Uint8 to_effect_byte(float normalized_0_to_1) const;
    Uint8 to_volume_byte(float normalized_0_to_1) const;
    int denormalize(float normalized_0_to_1, int max) const;
};

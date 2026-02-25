#include "sound_engine.hpp"

#include <algorithm>
#include <cmath>

#include "player.hpp"

bool SoundEngine::initialize() {
    if (initialized) {
        return true;
    }

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            logger.error("Failed to initialize SDL audio subsystem: %s", SDL_GetError());
            return false;
        }
        owns_sdl_audio_subsystem = true;
    }

    const int requested_mix_flags = MIX_INIT_OGG | MIX_INIT_MP3;
    const int available_mix_flags = Mix_Init(requested_mix_flags);
    if ((available_mix_flags & requested_mix_flags) != requested_mix_flags) {
        logger.warn("SDL_mixer codec support incomplete (requested=0x%x, available=0x%x): %s", requested_mix_flags,
                    available_mix_flags, Mix_GetError());
    }

    if (Mix_OpenAudio(AUDIO_FREQUENCY, MIX_DEFAULT_FORMAT, AUDIO_CHANNELS, AUDIO_CHUNK_SIZE) != 0) {
        logger.error("Failed to open audio device: %s", Mix_GetError());
        Mix_Quit();
        mix_init = false;
        if (owns_sdl_audio_subsystem) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            owns_sdl_audio_subsystem = false;
        }
        return false;
    }
    mix_init = true;

    Mix_AllocateChannels(MIXING_CHANNELS);
    Mix_Volume(-1, MIX_MAX_VOLUME);
    Mix_VolumeMusic(MIX_MAX_VOLUME);

    initialized = true;
    const bool loaded_all_assets = load_sound_assets();
    if (!loaded_all_assets) {
        logger.fatal("SoundEngine initialized, but some audio assets failed to load");
    }

    logger = Logger("SoundEngine", LoggerCategory::Core);

    return true;
}

void SoundEngine::shutdown() {
    if (initialized) {
        stop_music();
        stop_all_sounds();
        free_all_assets();
        Mix_CloseAudio();
        initialized = false;
    } else {
        free_all_assets();
    }

    if (mix_init) {
        Mix_Quit();
        mix_init = false;
    }

    if (owns_sdl_audio_subsystem) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        owns_sdl_audio_subsystem = false;
    }
}

bool SoundEngine::load_sound_assets() {
    bool ok = true;

    for (size_t i = 0; i < music_tracks.size(); ++i) {
        if (!load_music(static_cast<MusicTrack>(i))) {
            ok = false;
        }
    }

    for (size_t i = 0; i < sound_effects.size(); ++i) {
        if (!load_sound_effect(static_cast<SoundEffect>(i))) {
            ok = false;
        }
    }

    return ok;
}

bool SoundEngine::play_sound(const SoundEffect effect, const int loops, const int channel) {
    const int played_channel = start_sound_playback(effect, loops, channel);
    if (played_channel < 0) {
        return false;
    }
    reset_channel_spatialization(played_channel);
    return true;
}

bool SoundEngine::play_sound_panned(const SoundEffect effect, const float pan, const int loops, const int channel) {
    const int played_channel = start_sound_playback(effect, loops, channel);
    if (played_channel < 0) {
        return false;
    }

    bool ok = reset_channel_spatialization(played_channel);
    ok &= apply_channel_pan(played_channel, pan);
    return ok;
}

bool SoundEngine::play_sound_positional(const SoundEffect effect, const vec2& world_position, const float max_distance,
                                        const int loops, const int channel) {
    const int played_channel = start_sound_playback(effect, loops, channel);
    if (played_channel < 0) {
        return false;
    }

    const vec2 relative = world_position - g_player.transform().position;
    const float safe_max_distance = std::max(max_distance, MIN_POSITIONAL_DISTANCE);
    const float distance = std::sqrt(length2(relative));
    const float normalized_distance = std::clamp(distance / safe_max_distance, 0.f, 1.f);
    const Uint8 distance_effect = to_effect_byte(normalized_distance);

    constexpr float RAD_TO_DEG = 180.f / M_PI;
    float angle_degrees = std::atan2(relative.x, -relative.y) * RAD_TO_DEG;
    if (angle_degrees < 0.f) {
        angle_degrees += 360.f;
    }
    const auto angle = static_cast<Sint16>(static_cast<int>(std::lround(angle_degrees)) % 360);

    bool ok = reset_channel_spatialization(played_channel);
    if (Mix_SetPosition(played_channel, angle, distance_effect) == 0) {
        logger.warn("Mix_SetPosition failed on channel %d (angle=%d, distance=%u): %s", played_channel,
                    static_cast<int>(angle), static_cast<unsigned>(distance_effect), Mix_GetError());
        ok = false;
    }
    return ok;
}

bool SoundEngine::play_music(MusicTrack track, int loops) {
    if (!initialized) {
        logger.warn("play_music called before SoundEngine::initialize");
        return false;
    }

    Mix_Music* music = music_tracks[static_cast<size_t>(track)];
    if (music == nullptr) {
        logger.warn("Music track is not loaded");
        return false;
    }

    if (Mix_PlayMusic(music, loops) != 0) {
        logger.warn("Mix_PlayMusic failed: %s", Mix_GetError());
        return false;
    }
    return true;
}

void SoundEngine::stop_music() const {
    if (initialized) {
        Mix_HaltMusic();
    }
}

void SoundEngine::stop_all_sounds() const {
    if (initialized) {
        Mix_HaltChannel(-1);
    }
}

void SoundEngine::pause_music() const {
    if (initialized && Mix_PlayingMusic()) {
        Mix_PauseMusic();
    }
}

void SoundEngine::resume_music() const {
    if (initialized && Mix_PausedMusic()) {
        Mix_ResumeMusic();
    }
}

void SoundEngine::set_music_volume(const float volume) const {
    if (initialized) {
        Mix_VolumeMusic(to_volume_byte(volume));
    }
}

void SoundEngine::set_master_sound_volume(const float volume) const {
    if (initialized) {
        Mix_Volume(-1, to_volume_byte(volume));
    }
}

void SoundEngine::set_sound_volume(SoundEffect effect, const float volume) const {
    Mix_Chunk* chunk = sound_effects[static_cast<size_t>(effect)];
    if (chunk != nullptr) {
        Mix_VolumeChunk(chunk, to_volume_byte(volume));
    }
}

bool SoundEngine::load_music(MusicTrack track) {
    if (!initialized) {
        return false;
    }

    const auto index = static_cast<size_t>(track);
    free_music(track);

    const std::string& file_name = music_track_files[index];
    if (file_name.empty()) {
        return true;
    }

    music_tracks[index] = Mix_LoadMUS(music_path(file_name).c_str());
    if (music_tracks[index] == nullptr) {
        logger.warn("Failed to load music '%s': %s", file_name, Mix_GetError());
        return false;
    }
    return true;
}

bool SoundEngine::load_sound_effect(SoundEffect effect) {
    if (!initialized) {
        return false;
    }

    const auto index = static_cast<size_t>(effect);
    free_sound_effect(effect);

    const std::string& file_name = sound_effect_files[index];
    if (file_name.empty()) {
        return true;
    }

    sound_effects[index] = Mix_LoadWAV(sound_path(file_name).c_str());
    if (sound_effects[index] == nullptr) {
        logger.warn("Failed to load sound '%s': %s", file_name, Mix_GetError());
        return false;
    }
    return true;
}

int SoundEngine::start_sound_playback(SoundEffect effect, int loops, int channel) {
    if (!initialized) {
        logger.warn("play_sound called before SoundEngine::initialize");
        return -1;
    }

    Mix_Chunk* chunk = sound_effects[static_cast<size_t>(effect)];
    if (chunk == nullptr) {
        logger.warn("Sound effect is not loaded");
        return -1;
    }

    const int played_channel = Mix_PlayChannel(channel, chunk, loops);
    if (played_channel < 0) {
        logger.warn("Mix_PlayChannel failed: %s", Mix_GetError());
        return -1;
    }
    return played_channel;
}

void SoundEngine::free_music(MusicTrack track) {
    Mix_Music*& music = music_tracks[static_cast<size_t>(track)];
    if (music != nullptr) {
        Mix_FreeMusic(music);
        music = nullptr;
    }
}

void SoundEngine::free_sound_effect(SoundEffect effect) {
    Mix_Chunk*& chunk = sound_effects[static_cast<size_t>(effect)];
    if (chunk != nullptr) {
        Mix_FreeChunk(chunk);
        chunk = nullptr;
    }
}

void SoundEngine::free_all_assets() {
    for (size_t i = 0; i < sound_effects.size(); ++i) {
        free_sound_effect(static_cast<SoundEffect>(i));
    }
    for (size_t i = 0; i < music_tracks.size(); ++i) {
        free_music(static_cast<MusicTrack>(i));
    }
}

Uint8 SoundEngine::to_effect_byte(const float normalized_0_to_1) const {
    return static_cast<Uint8>(denormalize(normalized_0_to_1, EFFECT_MAX));
}

Uint8 SoundEngine::to_volume_byte(const float normalized_0_to_1) const {
    return static_cast<Uint8>(denormalize(normalized_0_to_1, MIX_MAX_VOLUME));
}

int SoundEngine::denormalize(const float normalized_0_to_1, const int max) const {
    const float clamped = std::clamp(normalized_0_to_1, 0.f, 1.f);
    return static_cast<int>(std::lround(clamped * static_cast<float>(max)));
}

bool SoundEngine::reset_channel_spatialization(const int channel) {
    bool ok = true;
    if (Mix_SetPanning(channel, EFFECT_MAX, EFFECT_MAX) == 0) {
        logger.warn("Mix_SetPanning reset failed on channel %d: %s", channel, Mix_GetError());
        ok = false;
    }
    if (Mix_SetDistance(channel, 0) == 0) {
        logger.warn("Mix_SetDistance reset failed on channel %d: %s", channel, Mix_GetError());
        ok = false;
    }
    return ok;
}

bool SoundEngine::apply_channel_pan(const int channel, const float pan) {
    const float clamped_pan = std::clamp(pan, -1.f, 1.f);
    const float left_gain = (clamped_pan > 0.f) ? (1.f - clamped_pan) : 1.f;
    const float right_gain = (clamped_pan < 0.f) ? (1.f + clamped_pan) : 1.f;
    const Uint8 left = to_effect_byte(left_gain);
    const Uint8 right = to_effect_byte(right_gain);

    if (Mix_SetPanning(channel, left, right) == 0) {
        logger.warn("Mix_SetPanning failed on channel %d: %s", channel, Mix_GetError());
        return false;
    }
    return true;
}

SoundEngine::~SoundEngine() {
    shutdown();
}

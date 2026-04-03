#include "sound_engine.hpp"

#include <cctype>

#include "player.hpp"
#include "randomizer.hpp"
#include "utilities.hpp"

bool SoundEngine::initialize() {
    if (initialized) {
        return true;
    }

    logger = Logger("SoundEngine", LoggerCategory::Core);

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
    free_all_assets();

    bool ok = true;
    const std::filesystem::path sounds_root = sound_path("");
    const std::filesystem::path music_root = music_path("");

    auto load_directory = [this, &ok](const std::filesystem::path& root, const bool is_music) {
        if (!std::filesystem::exists(root)) {
            logger.warn("Audio asset directory not found: %s", root.string().c_str());
            ok = false;
            return;
        }

        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
                if (!entry.is_regular_file() || !is_supported_audio_file(entry.path())) {
                    continue;
                }

                const bool loaded =
                    is_music ? load_music_file(root, entry.path()) : load_sound_effect_file(root, entry.path());
                if (!loaded) {
                    ok = false;
                    logger.warn("Failed to load audio asset: %s", entry.path().c_str());
                }
            }
        } catch (const std::filesystem::filesystem_error& e) {
            logger.warn("Failed to scan audio asset directory '%s': %s", root.string().c_str(), e.what());
            ok = false;
        }
    };

    load_directory(music_root, true);
    load_directory(sounds_root, false);

    return ok;
}

bool SoundEngine::play_sound(const std::string_view sound_id, const float volume, const int loops, const int channel) {
    const int played_channel = start_sound_playback(sound_id, loops, channel);
    if (played_channel < 0) {
        return false;
    }
    Mix_Volume(played_channel, to_volume_byte(volume));
    reset_channel_spatialization(played_channel);
    return true;
}

bool SoundEngine::play_sound_random(const std::string_view group_id, const float volume, const int loops,
                                    const int channel) {
    const std::string sound_id = pick_random_sound_id(group_id);
    if (sound_id.empty()) {
        return false;
    }
    return play_sound(sound_id, volume, loops, channel);
}

bool SoundEngine::play_sound_panned(const std::string_view sound_id, const float pan, const float volume,
                                    const int loops, const int channel) {
    const int played_channel = start_sound_playback(sound_id, loops, channel);
    if (played_channel < 0) {
        return false;
    }
    Mix_Volume(played_channel, to_volume_byte(volume));

    bool ok = reset_channel_spatialization(played_channel);
    ok &= apply_channel_pan(played_channel, pan);
    return ok;
}

bool SoundEngine::play_sound_random_panned(const std::string_view group_id, const float pan, const float volume,
                                           const int loops, const int channel) {
    const std::string sound_id = pick_random_sound_id(group_id);
    if (sound_id.empty()) {
        return false;
    }
    return play_sound_panned(sound_id, pan, volume, loops, channel);
}

bool SoundEngine::play_sound_positional(const std::string_view sound_id, const vec2& world_position,
                                        const float max_distance, const float volume, const int loops,
                                        const int channel) {
    const vec2 relative = world_position - g_player.transform().position;
    const float safe_max_distance = std::max(max_distance, MIN_POSITIONAL_DISTANCE);
    const float distance = std::sqrt(length2(relative));

    // Skip inaudible one-shot sounds so distant entities don't consume mixer channels.
    if (loops == 0 && distance >= safe_max_distance) {
        return false;
    }

    const int played_channel = start_sound_playback(sound_id, loops, channel);
    if (played_channel < 0) {
        return false;
    }
    Mix_Volume(played_channel, to_volume_byte(volume));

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

bool SoundEngine::play_sound_random_positional(const std::string_view group_id, const vec2& world_position,
                                               const float max_distance, const float volume, const int loops,
                                               const int channel) {
    const std::string sound_id = pick_random_sound_id(group_id);
    if (sound_id.empty()) {
        return false;
    }
    return play_sound_positional(sound_id, world_position, max_distance, volume, loops, channel);
}

bool SoundEngine::play_music(const std::string_view track_id, int loops) {
    if (!initialized) {
        logger.warn("play_music called before SoundEngine::initialize");
        return false;
    }

    const auto it = music_tracks.find(std::string(track_id));
    if (it == music_tracks.end() || it->second == nullptr) {
        logger.warn("Music track '%.*s' is not loaded", static_cast<int>(track_id.size()), track_id.data());
        return false;
    }
    Mix_Music* music = it->second;

    if (Mix_PlayMusic(music, loops) != 0) {
        logger.warn("Mix_PlayMusic failed: %s", Mix_GetError());
        return false;
    }
    current_music_track = std::string(track_id);
    return true;
}

void SoundEngine::stop_music() {
    if (initialized) {
        Mix_HaltMusic();
    }
    current_music_track.clear();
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

void SoundEngine::set_music_volume(const float volume) {
    if (initialized) {
        music_volume = volume;
        Mix_VolumeMusic(to_volume_byte(volume));
    }
}

void SoundEngine::set_master_sound_volume(const float volume) const {
    if (initialized) {
        Mix_Volume(-1, to_volume_byte(volume));
    }
}

void SoundEngine::set_sound_volume(const std::string_view sound_id, const float volume) const {
    const auto it = sound_effects.find(std::string(sound_id));
    if (it != sound_effects.end() && it->second != nullptr) {
        Mix_VolumeChunk(it->second, to_volume_byte(volume));
    }
}

bool SoundEngine::load_music_file(const std::filesystem::path& root, const std::filesystem::path& file_path) {
    const std::string id = make_asset_id(root, file_path);
    if (id.empty()) {
        logger.warn("Failed to make music id for '%s'", file_path.string().c_str());
        return false;
    }

    if (music_tracks.find(id) != music_tracks.end()) {
        logger.warn("Duplicate music asset id '%s' (file '%s')", id.c_str(), file_path.string().c_str());
        return false;
    }

    Mix_Music* music = Mix_LoadMUS(file_path.string().c_str());  // NOLINT
    if (music == nullptr) {
        logger.warn("Failed to load music '%s' (%s): %s", id.c_str(), file_path.string().c_str(), Mix_GetError());
        return false;
    }

    music_tracks.emplace(id, music);
    return true;
}

bool SoundEngine::load_sound_effect_file(const std::filesystem::path& root, const std::filesystem::path& file_path) {
    const std::string id = make_asset_id(root, file_path);
    if (id.empty()) {
        logger.warn("Failed to make sound id for '%s'", file_path.string().c_str());
        return false;
    }

    if (sound_effects.find(id) != sound_effects.end()) {
        logger.warn("Duplicate sound asset id '%s' (file '%s')", id.c_str(), file_path.string().c_str());
        return false;
    }

    Mix_Chunk* chunk = Mix_LoadWAV(file_path.string().c_str());  // NOLINT
    if (chunk == nullptr) {
        logger.warn("Failed to load sound '%s' (%s): %s", id.c_str(), file_path.string().c_str(), Mix_GetError());
        return false;
    }

    sound_effects.emplace(id, chunk);
    index_sound_groups_for_id(id);
    return true;
}

int SoundEngine::start_sound_playback(const std::string_view sound_id, int loops, int channel) {
    if (!initialized) {
        logger.warn("play_sound called before SoundEngine::initialize");
        return -1;
    }

    const auto it = sound_effects.find(std::string(sound_id));
    if (it == sound_effects.end() || it->second == nullptr) {
        logger.warn("Sound effect '%.*s' is not loaded", static_cast<int>(sound_id.size()), sound_id.data());
        return -1;
    }
    Mix_Chunk* chunk = it->second;

    const int played_channel = Mix_PlayChannel(channel, chunk, loops);
    if (played_channel < 0) {
        logger.warn("Mix_PlayChannel failed: %s", Mix_GetError());
        return -1;
    }
    return played_channel;
}

std::string SoundEngine::pick_random_sound_id(const std::string_view group_id) {
    const std::string normalized_group_id = normalize_group_id(group_id);
    const auto pick_from_group = [this](const std::string& candidate_group_id) -> std::string {
        const auto it = sound_groups.find(candidate_group_id);
        if (it == sound_groups.end() || it->second.empty()) {
            return "";
        }

        const int index = Randomizer::get_random_int(0, static_cast<int>(it->second.size()) - 1);
        return it->second[static_cast<size_t>(index)];
    };

    std::string picked_sound_id = pick_from_group(normalized_group_id);
    if (!picked_sound_id.empty()) {
        return picked_sound_id;
    }

    std::string fallback_base = normalized_group_id;
    while (true) {
        if (fallback_base.empty()) {
            break;
        }

        const auto slash = fallback_base.rfind('/');
        if (slash == std::string::npos) {
            fallback_base.clear();
        } else {
            fallback_base.resize(slash);
        }

        const std::string fallback_group_id = fallback_base.empty() ? "default" : fallback_base + "/default";
        picked_sound_id = pick_from_group(fallback_group_id);
        if (!picked_sound_id.empty()) {
            return picked_sound_id;
        }
    }

    logger.warn("Sound group '%.*s' is empty or not found", static_cast<int>(group_id.size()), group_id.data());
    return "";
}

void SoundEngine::index_sound_groups_for_id(const std::string& sound_id) {
    sound_groups[""].push_back(sound_id);

    std::string group = sound_id;
    const auto slash = group.rfind('/');
    if (slash == std::string::npos) {
        return;
    }
    group.resize(slash);

    while (!group.empty()) {
        sound_groups[group].push_back(sound_id);
        const auto next_slash = group.rfind('/');
        if (next_slash == std::string::npos) {
            break;
        }
        group.resize(next_slash);
    }
}

void SoundEngine::free_all_assets() {
    for (auto& [id, chunk] : sound_effects) {
        if (chunk != nullptr) {
            Mix_FreeChunk(chunk);
        }
    }
    sound_effects.clear();
    sound_groups.clear();

    for (auto& [id, music] : music_tracks) {
        if (music != nullptr) {
            Mix_FreeMusic(music);
        }
    }
    music_tracks.clear();
}

bool SoundEngine::is_supported_audio_file(const std::filesystem::path& file_path) {
    std::string extension = file_path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension == ".ogg" || extension == ".wav" || extension == ".mp3";
}

std::string SoundEngine::make_asset_id(const std::filesystem::path& root, const std::filesystem::path& file_path) {
    std::filesystem::path relative = file_path.lexically_relative(root);
    if (relative.empty()) {
        return "";
    }
    relative.replace_extension();
    return relative.generic_string();
}

std::string SoundEngine::normalize_group_id(const std::string_view group_id) {
    std::string normalized(group_id);
    while (!normalized.empty() && normalized.front() == '/') {
        normalized.erase(normalized.begin());
    }
    while (!normalized.empty() && normalized.back() == '/') {
        normalized.pop_back();
    }
    return normalized;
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

void SoundEngine::crossfade_music(const std::string_view track_id, int fade_ms) {
    const std::string target(track_id);

    // Don't restart the same track, and don't override a pending transition to the same track
    if (target == current_music_track || target == pending_track) {
        return;
    }

    pending_track = target;
    pending_fade_ms = fade_ms / 2;

    if (Mix_PlayingMusic()) {
        Mix_FadeOutMusic(pending_fade_ms);
    }
    // If nothing is playing, update_music_transition will pick it up next frame
}

void SoundEngine::update_music_transition() {
    if (pending_track.empty()) {
        return;
    }

    // Wait for the fade-out to finish
    if (Mix_PlayingMusic()) {
        return;
    }

    const auto it = music_tracks.find(pending_track);
    if (it != music_tracks.end() && it->second != nullptr) {
        Mix_FadeInMusic(it->second, -1, pending_fade_ms);
        Mix_VolumeMusic(to_volume_byte(music_volume));
        current_music_track = pending_track;
    } else {
        logger.warn("Pending music track '%s' not found", pending_track.c_str());
    }
    pending_track.clear();
}

const std::string& SoundEngine::get_current_music_track() const {
    return current_music_track;
}

SoundEngine::~SoundEngine() {
    shutdown();
}

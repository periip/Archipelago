
#pragma once

#include <nlohmann/json.hpp>

#include "render/common.hpp"
#include "transform.hpp"

using json = nlohmann::json;

// TODO(Blake): Make a struct that follows the spec of pixel_16_woods.json to translate JSON to C++ struct and vice
// versa
// TODO(Blake): Refer to other files under json folder to learn about the translation
inline void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj) {}

inline void from_json([[maybe_unused]] const json& j, [[maybe_unused]] SpriteAtlasObject& obj) {}

#pragma once

#include <nlohmann/json.hpp>

#include "render/vertices.hpp"

using json = nlohmann::json;

inline void to_json(json& j, const SpriteVertex& v) {
    j = json{{"position", v.position}, {"texCoord", v.tex_coord}};
}

inline void from_json(const json& j, SpriteVertex& v) {
    j.at("position").get_to(v.position);
    j.at("texCoord").get_to(v.tex_coord);
}

inline void to_json(json& j, const ScreenVertex& v) {
    j = json{{"position", v.position}};
}

inline void from_json(const json& j, ScreenVertex& v) {
    j.at("position").get_to(v.position);
}

inline void to_json(json& j, const CharacterVertex& v) {
    j = json{{"position", v.position}, {"texCoord", v.tex_coord}};
}

inline void from_json(const json& j, CharacterVertex& v) {
    j.at("position").get_to(v.position);
    j.at("texCoord").get_to(v.tex_coord);
}

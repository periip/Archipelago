
#pragma once

#include <iostream>
#include <nlohmann/json.hpp>

#include "glm.hpp"
#include "systems/render_system.hpp"
#include "transform.hpp"

using json = nlohmann::json;

// TODO(Blake): Make a struct that follows the spec of pixel_16_woods.json to translate JSON to C++ struct and vice
// versa
// TODO(Blake): Refer to other files under json folder to learn about the translation
inline void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj) {
    j = json{{"name", obj.name},
             {"position", {{"x", obj.position.x}, {"y", obj.position.y}}},
             {"imageSize", {{"x", obj.image_size.x}, {"y", obj.image_size.y}}},
             {"size", {{"x", obj.size.x}, {"y", obj.size.y}}}};
}

inline void from_json([[maybe_unused]] const json& j, [[maybe_unused]] SpriteAtlasObject& obj) {
    j.at("name").get_to(obj.name);
    j.at("position").get_to(obj.position);
    j.at("imageSize").get_to(obj.image_size);
    std::cout << "OK" << std::endl;
    if (j.contains("size")) {
        j.at("size").contains("x") ? j.at("size").at("x").get_to(obj.size.x) : obj.size.x = -1;
        j.at("size").contains("y") ? j.at("size").at("y").get_to(obj.size.y) : obj.size.y = -1;
    } else {
        obj.size = vec2(-1.f);
    }
}

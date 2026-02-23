
#pragma once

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
    float aspect_ratio = obj.image_size.x / obj.image_size.y;
    if (j.contains("size")) {
        if (j.at("size").contains("x") && j.at("size").contains("y")) {
            j.at("size").get_to(obj.size);
        } else if (j.at("size").contains("x")) {
            j.at("size").at("x").get_to(obj.size.x);
            obj.size.y = obj.size.x / aspect_ratio;
        } else if (j.at("size").contains("y")) {
            j.at("size").at("y").get_to(obj.size.y);
            obj.size.x = obj.size.y * aspect_ratio;
        }
    } else {
        obj.size = RenderSystem::get_instance()->get_default_size(aspect_ratio);
    }
}


#pragma once

#include <nlohmann/json.hpp>

#include "render/common.hpp"
#include "transform.hpp"

using json = nlohmann::json;

// TODO(Blake): Make a struct that follows the spec of pixel_16_woods.json to translate JSON to C++ struct and vice
// versa
// TODO(Blake): Refer to other files under json folder to learn about the translation
inline void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj) {
    j = json{{"name", obj.name}, {"position", {{"x", obj.position.x}{"y", obj.position.y}}}, {"imageSize", {{"x", obj.image_size.x}{"y", obj.image_size.y}}}, {"size", {{"x", obj.size.x}{"y", obj.size.y}}}};
}

inline void from_json([[maybe_unused]] const json& j, [[maybe_unused]] SpriteAtlasObject& obj) {
    j.at("name").get_to.(obj.name);
    float pos_x = j.at("position").at("x");
    float pos_y = j.at("position").at("y");
    obj.position = vec2(pos_x, pos_y);
    float img_x = j.at("imageSize").at("x");
    float img_y = j.at("imageSize").at("y");
    obj.image_size = vec2(img_x, img_y);
    
    obj.size = vec2(0.f,0.f);

    auto has_size = j.find("size");
    if (has_size != response.end()) {
        auto has_size_x = j.at("size").find("x");
        if (has_size_x != response.end()) {
            obj.size.x = j.at("size").at("x");
        }
        auto has_size_y = j.at("size").find("y");
        if (has_size_y != response.end()) {
            obj.size.y = j.at("size").at("y");
        }
    }
}

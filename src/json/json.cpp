#include "common.hpp"
#include "core/ecs/components.hpp"
#include "render/vertices.hpp"

namespace glm {
void to_json(json& j, const vec2& v) {
    j = json{{"x", v[0]}, {"y", v[1]}};
}

void from_json(const json& j, vec2& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
}

void to_json(json& j, const vec3& v) {
    j = json{{"x", v[0]}, {"y", v[1]}, {"z", v[2]}};
}

void from_json(const json& j, vec3& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
    j.at("z").get_to(v.z);
}

void to_json(json& j, const vec4& v) {
    j = json{{"x", v[0]}, {"y", v[1]}, {"z", v[2]}, {"w", v[3]}};
}

void from_json(const json& j, vec4& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
    j.at("z").get_to(v.z);
    j.at("w").get_to(v.w);
}

void to_json(json& j, const ivec2& v) {
    j = json{{"x", v[0]}, {"y", v[1]}};
}

void from_json(const json& j, ivec2& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
}

void to_json(json& j, const i16vec2& v) {
    j = json{{"x", v[0]}, {"y", v[1]}};
}

void from_json(const json& j, i16vec2& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
}

void to_json(json& j, const mat3& m) {
    j = json{m[0], m[1], m[2]};
}

void from_json(const json& j, mat3& m) {
    j.at(0).get_to(m[0]);
    j.at(1).get_to(m[1]);
    j.at(2).get_to(m[2]);
}

}  // namespace glm

void to_json(json& j, const SceneObject& obj) {
    j = json{{"spriteName", obj.sprite_name}, {"anchor", obj.anchor}, {"transform", obj.transform}};
}

void from_json(const json& j, SceneObject& obj) {
    j.at("spriteName").get_to(obj.sprite_name);
    j.contains("anchor") ? j.at("anchor").get_to(obj.anchor) : obj.anchor = "center";
    j.at("transform").get_to(obj.transform);
}

void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj) {
    j = json{{"name", obj.name},
             {"position", {{"x", obj.position.x}, {"y", obj.position.y}}},
             {"imageSize", {{"x", obj.image_size.x}, {"y", obj.image_size.y}}},
             {"size", {{"x", obj.size.x}, {"y", obj.size.y}}},
             {"margin", obj.margin}};
}

void from_json(const json& j, SpriteAtlasObject& obj) {
    j.at("name").get_to(obj.name);
    j.at("position").get_to(obj.position);
    j.at("imageSize").get_to(obj.image_size);
    if (j.contains("margin")) {
        j.at("margin").get_to(obj.margin);
    } else {
        obj.margin = vec4(0.f);
    }
    if (j.contains("size")) {
        j.at("size").contains("x") ? j.at("size").at("x").get_to(obj.size.x) : obj.size.x = -1;
        j.at("size").contains("y") ? j.at("size").at("y").get_to(obj.size.y) : obj.size.y = -1;
    } else {
        obj.size = vec2(-1.f);
    }
}

void to_json(json& j, const Transform& t) {
    j = json{{"position", t.position}, {"scale", t.scale}, {"rotation", t.rotation}};
}

void from_json(const json& j, Transform& t) {
    j.at("position").get_to(t.position);
    j.at("scale").get_to(t.scale);
    j.at("rotation").get_to(t.rotation);
}

void to_json(json& j, const SpriteVertex& v) {
    j = json{{"position", v.position}, {"texCoord", v.tex_coord}};
}

void from_json(const json& j, SpriteVertex& v) {
    j.at("position").get_to(v.position);
    j.at("texCoord").get_to(v.tex_coord);
}

void to_json(json& j, const ScreenVertex& v) {
    j = json{{"position", v.position}};
}

void from_json(const json& j, ScreenVertex& v) {
    j.at("position").get_to(v.position);
}

void to_json(json& j, const TileVertex& v) {
    j = json{{"position", v.position}};
}

void from_json(const json& j, TileVertex& v) {
    j.at("position").get_to(v.position);
}

void to_json(json& j, const TextVertex& v) {
    j = json{{"position", v.position}, {"texCoord", v.tex_coord}};
}

void from_json(const json& j, TextVertex& v) {
    j.at("position").get_to(v.position);
    j.at("texCoord").get_to(v.tex_coord);
}

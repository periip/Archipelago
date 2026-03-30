#pragma once

#include <nlohmann/json_fwd.hpp>

#include "render/vertices.hpp"

using json = nlohmann::json;

void to_json(json& j, const SpriteVertex& v);
void from_json(const json& j, SpriteVertex& v);

void to_json(json& j, const ScreenVertex& v);
void from_json(const json& j, ScreenVertex& v);

void to_json(json& j, const TileVertex& v);
void from_json(const json& j, TileVertex& v);

void to_json(json& j, const TextVertex& v);
void from_json(const json& j, TextVertex& v);

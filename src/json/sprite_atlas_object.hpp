
#pragma once

#include <nlohmann/json_fwd.hpp>
#include <optional>

#include "glm.hpp"
#include "transform.hpp"

using json = nlohmann::json;

// template <class T>
// inline void to_json(json& j, const std::optional<T>& opt) {
//     if (opt.has_value()) {
//         j = opt.value();
//     } else {
//         j = nullptr;
//     }
// }

// template <class T>
// inline void from_json(const json& j, std::optional<T>& opt) {
//     if (j.is_null()) {
//         opt = std::nullopt;
//     } else {
//         opt = j.get<T>();
//     }
// }

void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj);
void from_json([[maybe_unused]] const json& j, [[maybe_unused]] SpriteAtlasObject& obj);

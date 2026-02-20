#pragma once

#include <glm/matrix.hpp>
#include <string>

using Anchor = glm::vec2;

namespace Anchors {

const Anchor CENTER{0.f, 0.f};
const Anchor TOP_LEFT{-0.5f, 0.5f};
const Anchor TOP_RIGHT{0.5f, 0.5f};
const Anchor BOTTOM_LEFT{-0.5f, -0.5f};
const Anchor BOTTOM_RIGHT{0.5f, -0.5f};
const Anchor TOP{0.f, 0.5f};
const Anchor BOTTOM{0.f, -0.5f};
const Anchor LEFT{-0.5f, 0.f};
const Anchor RIGHT{0.5f, 0.f};

Anchor string_to_anchor(const std::string& anchor_name);
};  // namespace Anchors

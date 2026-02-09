#pragma once
#include <functional>

using EasingFunction = std::function<float(float)>;

namespace EasingFunctions {
extern EasingFunction linear;
extern EasingFunction ease_in_quad;
extern EasingFunction ease_out_quad;
};  // namespace EasingFunctions

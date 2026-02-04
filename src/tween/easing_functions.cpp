#include "easing_functions.hpp"

#include <functional>

namespace EasingFunctions {
std::function<float(float)> linear = [](float p) -> float { return p; };
};  // namespace EasingFunctions

#include "easing_functions.hpp"

// Easing functions referenced from https://easings.net/
namespace EasingFunctions {
EasingFunction linear = [](float p) -> float { return p; };
EasingFunction ease_in_quad = [](float p) -> float { return p * p; };
EasingFunction ease_out_quad = [](float p) -> float {
    return 1.f - (1.f - p) * (1.f - p);
};
};  // namespace EasingFunctions

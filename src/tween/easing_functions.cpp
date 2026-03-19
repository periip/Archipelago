#include "easing_functions.hpp"

// Easing functions referenced from https://easings.net/
namespace {
std::array<EasingFunction, static_cast<size_t>(EasingType::EASING_FUNCTION_COUNT)> easing_function_array = {
    [](float t) { return t; },                      // LINEAR
    [](float t) { return t * t; },                  // EASE_IN_QUAD
    [](float t) { return 1 - (1 - t) * (1 - t); },  // EASE_OUT_QUAD
};
};  // namespace

EasingFunction get_easing_function(EasingType func_enum) {
    return easing_function_array[static_cast<size_t>(func_enum)];
};

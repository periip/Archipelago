#pragma once
#include <functional>

using EasingFunction = std::function<float(float)>;

enum class EasingType : char {
    LINEAR,
    EASE_IN_QUAD,
    EASE_OUT_QUAD,
    EASING_FUNCTION_COUNT,
};

EasingFunction get_easing_function(EasingType func_enum);

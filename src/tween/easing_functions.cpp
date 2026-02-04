#include "easing_functions.hpp"

#include <functional>

std::function<float(float)> EasingFunctions::linear = [](float p) -> float {
    return p;
};

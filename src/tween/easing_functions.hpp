#pragma once
#include <functional>

using EasingFunction = std::function<float(float)>;

namespace EasingFunctions {
extern EasingFunction linear;
};

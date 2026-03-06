#pragma once
#include "core/ecs/components.hpp"

struct SceneObject {
    std::string sprite_name;
    std::string anchor;
    Transform transform;
};

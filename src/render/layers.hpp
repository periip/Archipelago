#pragma once

#include <string>

enum class LayerType : char { BACKGROUND, GROUND_OBJECTS, OBJECTS, EFFECTS, OBJECTS_HUD, UI, COUNT };

LayerType string_to_layer_type(const std::string& name);

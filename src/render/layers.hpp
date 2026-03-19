#pragma once

#include <string>

enum class LayerType { BACKGROUND, GROUND_OBJECTS, OBJECTS, PLAYER, EFFECTS, OBJECTS_HUD, UI, COUNT };

LayerType string_to_layer_type(const std::string& name);

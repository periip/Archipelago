#pragma once

#include <string>
enum class LayerType { BACKGROUND, GROUND_OBJECTS, OBJECTS, EFFECTS, OBJECTS_HUD, UI, LAYER_TYPE_COUNT };

LayerType string_to_layer_type(const std::string& name);

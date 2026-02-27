#pragma once

#include <string>
enum class LayerType { BACKGROUND, GROUND_OBJECTS, OBJECTS, OBJECTS_HUD, EFFECTS, UI, LAYER_TYPE_COUNT };

LayerType string_to_layer_type(const std::string& name);

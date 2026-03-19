#include "layers.hpp"

#include "core/logger.hpp"

namespace {
Logger logger("layers", LoggerCategory::Render);
}

LayerType string_to_layer_type(const std::string& name) {
    const std::unordered_map<std::string, LayerType> mapper = {{"background", LayerType::BACKGROUND},
                                                               {"groundObjects", LayerType::GROUND_OBJECTS},
                                                               {"objects", LayerType::OBJECTS},
                                                               {"player", LayerType::PLAYER},
                                                               {"objectsHud", LayerType::OBJECTS_HUD},
                                                               {"effects", LayerType::EFFECTS},
                                                               {"ui", LayerType::UI}};
    if (mapper.find(name) == mapper.end()) {
        logger.fatal("Layer name '%s' cannot be found", name);
        assert(false);
    }
    return mapper.at(name);
}

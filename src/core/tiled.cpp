#include "map.hpp"

const cute_tiled_layer_t* Map::get_object_layer(const std::string_view layer_name) const {
    if (!map) {
        return nullptr;
    }

    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (layer->objects && layer->name.ptr && layer_name == layer->name.ptr) {
            return layer;
        }
        layer = layer->next;
    }

    return nullptr;
}

std::vector<TiledObjectView> Map::get_layer_objects(const std::string_view layer_name) const {
    std::vector<TiledObjectView> objects;
    const cute_tiled_layer_t* layer = get_object_layer(layer_name);
    if (!layer) {
        return objects;
    }

    for (const cute_tiled_object_t* obj = layer->objects; obj; obj = obj->next) {
        TiledObjectView view;
        view.id = obj->id;
        view.name = obj->name.ptr ? obj->name.ptr : "";
        view.type = obj->type.ptr ? obj->type.ptr : "";
        view.position = vec2(obj->x, invert_world_y(obj->y));
        view.size = vec2(obj->width, obj->height);
        view.rotation = obj->rotation;
        view.visible = obj->visible != 0;
        view.raw = obj;
        objects.push_back(view);
    }

    return objects;
}

const cute_tiled_property_t* Map::get_object_property(const cute_tiled_object_t* object,
                                                      const std::string_view property_name) const {
    if (!object) {
        return nullptr;
    }

    for (int p = 0; p < object->property_count; p++) {
        const cute_tiled_property_t& prop = object->properties[p];
        if (prop.name.ptr && property_name == prop.name.ptr) {
            return &prop;
        }
    }

    return nullptr;
}

std::optional<int> Map::get_object_property_int(const cute_tiled_object_t* object,
                                                const std::string_view property_name) const {
    const cute_tiled_property_t* prop = get_object_property(object, property_name);
    if (!prop) {
        return std::nullopt;
    }

    if (prop->type == CUTE_TILED_PROPERTY_INT) {
        return prop->data.integer;
    }
    if (prop->type == CUTE_TILED_PROPERTY_BOOL) {
        return prop->data.boolean;
    }

    return std::nullopt;
}

std::optional<float> Map::get_object_property_float(const cute_tiled_object_t* object,
                                                    const std::string_view property_name) const {
    const cute_tiled_property_t* prop = get_object_property(object, property_name);
    if (!prop) {
        return std::nullopt;
    }

    if (prop->type == CUTE_TILED_PROPERTY_FLOAT) {
        return prop->data.floating;
    }
    if (prop->type == CUTE_TILED_PROPERTY_INT) {
        return static_cast<float>(prop->data.integer);
    }

    return std::nullopt;
}

std::optional<std::string> Map::get_object_property_string(const cute_tiled_object_t* object,
                                                           const std::string_view property_name) const {
    const cute_tiled_property_t* prop = get_object_property(object, property_name);
    if (!prop) {
        return std::nullopt;
    }

    if (prop->type == CUTE_TILED_PROPERTY_STRING || prop->type == CUTE_TILED_PROPERTY_FILE) {
        return std::string(prop->data.string.ptr ? prop->data.string.ptr : "");
    }

    return std::nullopt;
}

std::optional<bool> Map::get_object_property_bool(const cute_tiled_object_t* object,
                                                  const std::string_view property_name) const {
    const cute_tiled_property_t* prop = get_object_property(object, property_name);
    if (!prop) {
        return std::nullopt;
    }

    if (prop->type == CUTE_TILED_PROPERTY_BOOL) {
        return prop->data.boolean != 0;
    }

    return std::nullopt;
}

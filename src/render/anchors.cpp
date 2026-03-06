#include "anchors.hpp"

#include "core/logger.hpp"

namespace {
static Logger logger("Anchors", LoggerCategory::Render);
};

namespace Anchors {
Anchor string_to_anchor(const std::string& anchor_name) {
    if (anchor_name == "center") {
        return Anchors::CENTER;
    } else if (anchor_name == "topLeft") {
        return Anchors::TOP_LEFT;
    } else if (anchor_name == "topRight") {
        return Anchors::TOP_RIGHT;
    } else if (anchor_name == "bottomLeft") {
        return Anchors::BOTTOM_LEFT;
    } else if (anchor_name == "bottomRight") {
        return Anchors::BOTTOM_RIGHT;
    } else if (anchor_name == "top") {
        return Anchors::TOP;
    } else if (anchor_name == "bottom") {
        return Anchors::BOTTOM;
    } else if (anchor_name == "left") {
        return Anchors::LEFT;
    } else if (anchor_name == "right") {
        return Anchors::RIGHT;
    } else {
        logger.fatal("Invalid anchor name: %s", anchor_name.c_str());
        assert(false);
        return Anchors::CENTER;  // Default to center to avoid undefined behavior
    }
}

};  // namespace Anchors

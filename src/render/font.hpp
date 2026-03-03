#pragma once
#include "core/common.hpp"

/// Holds all state information relevant to a character as loaded using FreeType
struct Character {
    unsigned int texture_id;  // ID handle of the glyph texture
    ivec2 size;               // Size of glyph
    ivec2 bearing;            // Offset from baseline to left/top of glyph
    unsigned int advance;     // Horizontal offset to advance to next glyph
};

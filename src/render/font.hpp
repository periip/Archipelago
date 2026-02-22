#include "core/common.hpp"

/// Holds all state information relevant to a character as loaded using FreeType
struct Character {
    unsigned int Texture_ID;  // ID handle of the glyph texture
    ivec2 Size;               // Size of glyph
    ivec2 Bearing;            // Offset from baseline to left/top of glyph
    unsigned int Advance;    // Horizontal offset to advance to next glyph
};

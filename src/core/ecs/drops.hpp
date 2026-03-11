#pragma once

#define SPRITE_SIZE 32
#define SPRITESHEET_COLS 6

enum class DropSprite {
    RABBIT_FOOT = 0,      // col=0, row=0, x=0, y=0
    RABBIT_MEAT = 1,      // col=1, row=0, x=32, y=0
    BEEF = 2,             // col=2, row=0, x=64, y=0
    LEATHER = 3,          // col=3, row=0, x=96, y=0
    FEATHER = 4,          // col=4, row=0, x=128, y=0
    FEATHER2 = 5,         // col=5, row=0, x=160, y=0
    CHICKEN = 6,          // col=0, row=1, x=0, y=32
    DONUT = 7,            // col=1, row=1, x=32, y=32
    PELT = 8,             // col=2, row=1, x=64, y=32
    SLIME = 9,            // col=3, row=1, x=96, y=32
    BONES = 10,           // col=4, row=1, x=128, y=32
    BLUE_MOON_WEED = 11,  // col=5, row=1, x=160, y=32
};

// Helper: get UV rect for a sprite (in pixels)
struct SpriteRect {
    int x, y, w, h;
};

inline SpriteRect GetSpriteRect(DropSprite s) {
    int idx = static_cast<int>(s);
    return {(idx % SPRITESHEET_COLS) * SPRITE_SIZE, (idx / SPRITESHEET_COLS) * SPRITE_SIZE, SPRITE_SIZE, SPRITE_SIZE};
}

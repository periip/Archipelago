#include "tile_system.hpp"
#include "core/player.hpp"
#include "core/common.hpp"

void TileSystem::initialize(const int a_priority) {
    timer = 0;
    is_colliding = false;
    GameSystem::initialize(a_priority);

    logger = Logger("TileSystem");
    logger.info("Successfully initialized TileSystem");

}

void TileSystem::step(float dt) {
    // Image image(texture_path("island.png"));
    // Motion& motion = g_player.motion();
    // Pixel pixel = image.get_pixel(motion.position.x, motion.position.y);
    // // logger.info(format("Checking pixel value of island at player position (%f, %f): ", 
    // //         motion.position.x, motion.position.y) + std::string(pixel));
    // Tile tile = find_tile_by_color(vec3(pixel.r, pixel.g, pixel.b));
    // // logger.info(format("Tile id is %d", tile.Type));

    // vec2 velocity = g_player.motion().velocity;
    // vec2 position = g_player.motion().position;
    
    // Pixel tr = image.get_pixel(position.x + 20, position.y + 20);
    // Pixel tl = image.get_pixel(position.x - 20, position.y + 20);
    // Pixel br = image.get_pixel(position.x + 20, position.y - 20);
    // Pixel bl = image.get_pixel(position.x - 20, position.y - 20);

    // Tile tr_tile = find_tile_by_color(vec3(tr.r, tr.g, tr.b));
    // Tile tl_tile = find_tile_by_color(vec3(tl.r, tl.g, tl.b));
    // Tile br_tile = find_tile_by_color(vec3(br.r, br.g, br.b));
    // Tile bl_tile = find_tile_by_color(vec3(bl.r, bl.g, bl.b));

    // // logger.info(format("tr %d BL %d br %d TL %d", tr_tile.isWalkable, tl_tile.isWalkable, br_tile.isWalkable, tl_tile.isWalkable));
    // is_colliding = !tr_tile.isWalkable || !tl_tile.isWalkable || !br_tile.isWalkable || !tl_tile.isWalkable; 
}


bool TileSystem::is_tile_walkable(vec2 position) {
    Image image(texture_path("island.png"));
    Motion& motion = g_player.motion();
    
    Pixel tr = image.get_pixel(position.x + 20, position.y + 20);
    Pixel tl = image.get_pixel(position.x - 20, position.y + 20);
    Pixel br = image.get_pixel(position.x + 20, position.y - 20);
    Pixel bl = image.get_pixel(position.x - 20, position.y - 20);

    Tile tr_tile = find_tile_by_color(vec3(tr.r, tr.g, tr.b));
    Tile tl_tile = find_tile_by_color(vec3(tl.r, tl.g, tl.b));
    Tile br_tile = find_tile_by_color(vec3(br.r, br.g, br.b));
    Tile bl_tile = find_tile_by_color(vec3(bl.r, bl.g, bl.b));

    // logger.info(format("tr %d BL %d br %d TL %d", tr_tile.isWalkable, tl_tile.isWalkable, br_tile.isWalkable, tl_tile.isWalkable));
    return tr_tile.isWalkable && tl_tile.isWalkable && br_tile.isWalkable && tl_tile.isWalkable; 
}

Tile TileSystem::find_tile_by_color(vec3 color) {
    for (Tile tile : tile_list) {
        if (tile.color == color) {
            return tile;
        }
    }
    logger.error("Tile cannot be found");
}

bool TileSystem::get_is_colliding() {
    return is_colliding;
}

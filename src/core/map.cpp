#include "core/common.hpp"
#include "core/map.hpp"

Logger Map::logger("Map");

Map::Map()
    : map_image(texture_path("island.png")) 
{}

bool Map::is_tile_walkable(vec2 position) {    
    Pixel tr = map_image.get_pixel(position.x + 20, position.y + 22);
    Pixel tl = map_image.get_pixel(position.x - 20, position.y + 22);
    Pixel br = map_image.get_pixel(position.x + 20, position.y - 22);
    Pixel bl = map_image.get_pixel(position.x - 20, position.y - 22);

    Tile tr_tile = find_tile_by_color(vec3(tr.r, tr.g, tr.b));
    Tile tl_tile = find_tile_by_color(vec3(tl.r, tl.g, tl.b));
    Tile br_tile = find_tile_by_color(vec3(br.r, br.g, br.b));
    Tile bl_tile = find_tile_by_color(vec3(bl.r, bl.g, bl.b));

    // logger.info(format("tr %d BL %d br %d TL %d", tr_tile.isWalkable, tl_tile.isWalkable, br_tile.isWalkable, tl_tile.isWalkable));
    return tr_tile.isWalkable && tl_tile.isWalkable && br_tile.isWalkable && tl_tile.isWalkable; 
}

Tile Map::get_tile(vec2 position) {
    Pixel pixel = map_image.get_pixel(position.x, position.y);
    return find_tile_by_color(vec3(pixel.r, pixel.g, pixel.b));
}

Tile Map::find_tile_by_color(vec3 color) {
    for (Tile tile : tile_list) {
        if (tile.color == color) {
            return tile;
        }
    }
    logger.error("Tile cannot be found");
    return tile_list[0];
}
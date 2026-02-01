#pragma once
#include <vector>
#include <unordered_map>
#include "../ext/stb_image/stb_image.h"
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <string>
using glm::vec2;
using glm::vec3;

// Tile component
struct Tile {
    int Type;
    vec2 position = {0, 0};
    bool isWalkable;
};


struct Tree {

};

// NPCs like bunnies, Yeti, wolves
struct Creature {
    int Type;
    vec2 position = {0, 0};
};


struct Player {
    vec2 position = {0, 0};
};

// used for Entities that cause damage
struct Deadly
{

};

struct Interactive {
    bool isPlaceable;
    bool isInteractiable;
};


// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl & chicken.vs.glsl)
struct ColoredVertex
{
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex
{
	vec3 position;
	vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh
{
	static bool loadFromOBJFile(std::string obj_path, std::vector<ColoredVertex>& out_vertices, std::vector<uint16_t>& out_vertex_indices, vec2& out_size);
	vec2 original_size = {1,1};
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};


enum class Tile_Types {
	WATER = 0,
	GRASS = 1,
	SNOW = 2,
	JUNGLE = 3,
	SAND = 4,
	DIRT = 5,
	WOOD = 6
};

enum class Creature_Types {
    BUNNIES = 0,
	YETI = 1,
	WOLFS = 2,
	BAT = 3,
	SLIME = 4,
	BUTTERFLY = 5
};


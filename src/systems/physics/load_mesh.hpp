#include <string>
#include <vector>

#include "core/ecs/components.hpp"

#ifndef _LOAD_OBJ_FILE
#define _LOAD_OBJ_FILE
bool loadFromObjFile(std::string obj_path, TriangleMesh& tm);
#endif  // !_LOAD_OBJ_FILE

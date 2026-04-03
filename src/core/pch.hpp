#pragma once

// Stdlib
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Third party libraries
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/hash.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/matrix.hpp>
#include <nlohmann/json.hpp>

#include "core/base_system.hpp"
#include "core/config.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/hashmap.hpp"
#include "core/format.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

#pragma once

#include "core/singleton.hpp"

class Game final : public Singleton<Game> {
public:
    bool save(const std::string& path);
    bool load(const std::string& path);
};

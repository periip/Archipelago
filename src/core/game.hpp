#pragma once

#include "core/singleton.hpp"

class Game final : public Singleton<Game> {
public:
    bool save(const std::string& file_name);
    bool load(const std::string& file_name);
};

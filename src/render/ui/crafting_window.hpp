#pragma once

#include "core/logger.hpp"
#include "core/singleton.hpp"

class CraftingWindow : Singleton<CraftingWindow> {
    Logger logger;

public:
    void initialize();
    void draw(bool& draw);
};

#pragma once

#include "core/logger.hpp"
#include "core/singleton.hpp"

class InventoryWindow : Singleton<InventoryWindow> {
    Logger logger;

public:
    void initialize();
    void draw(bool& draw);
};

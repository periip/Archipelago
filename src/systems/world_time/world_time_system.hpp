#include "core/world_time/world_time.hpp"
#include "core/randomizer.hpp"

class WorldTimeSystem {
    public:
        
        WorldTime world;

        void init();
        void update();

        void newDay();

        void updateTides();
};
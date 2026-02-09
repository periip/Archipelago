#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

class PhysSystemDraw : public GameSystem<PhysSystemDraw> {
    int priority;

    public:

    void initialize(int a_priority);

    void step(float dt) override;

    private:
};

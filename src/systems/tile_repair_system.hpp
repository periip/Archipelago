#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "systems/game_system.hpp"

class TileRepairSystem : public GameSystem<TileRepairSystem> {
    friend class Singleton<TileRepairSystem>;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    void reset_all();
    std::string get_system_name() override;
};

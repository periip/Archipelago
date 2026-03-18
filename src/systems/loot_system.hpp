#include "core/singleton.hpp"
#include "game_system.hpp"

class LootSystem final : public GameSystem<LootSystem> {
    friend class Singleton<LootSystem>;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};

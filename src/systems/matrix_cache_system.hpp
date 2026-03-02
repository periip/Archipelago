#include <vector>

#include "core/base_system.hpp"
#include "game_system.hpp"

class MatrixCacheSystem final : public GameSystem<MatrixCacheSystem> {
public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};

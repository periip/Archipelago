#include <iostream>
#include <entt/entity/registry.hpp>

struct Position {
    float x;
    float y;

    Position (float x = 0, float y = 0) : x(x), y(y) {}
};

int main() {
    entt::registry registry;
    for (auto i = 0; i < 5; i++) {
        const auto entity = registry.create();
        registry.emplace<Position>(entity, i + 1, (i + 1) * (i + 1));
    }

    auto view = registry.view<Position>();
    for (auto entity : view) {
        auto [position] = view.get(entity); 
        std::cout << position.x << ' ' << position.y << std::endl;
    }

    std::cout << "Hello World" << std::endl;
    return 0;
}
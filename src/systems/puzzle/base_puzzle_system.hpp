#include <string>

#include "core/base_system.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "systems/main_puzzle_system.hpp"

template <class T, typename Controller, typename PuzzleBlock>
class BasePuzzleSystem : public BaseSystem, public Singleton<T> {
    friend class Singleton<T>;

protected:
    Logger logger;
    ComponentContainer<Controller>* controllers;
    ComponentContainer<PuzzleBlock>* puzzle_blocks;
    ~BasePuzzleSystem() override = default;

    virtual void handle_puzzle_block(float dt, Controller& controller, const Entity& entity,
                                     PuzzleBlock& puzzle_block) = 0;

public:
    /**
     * @brief Initialize the Puzzle System and register it to the Main Puzzle System.
     *
     * @param a_priority
     */
    void initialize(int a_priority) override {
        logger = Logger(get_system_name(), LoggerCategory::Puzzle);

        BaseSystem::initialize(a_priority);
        auto instance = static_cast<BaseSystem*>(this);
        MainPuzzleSystem::get_instance()->register_puzzle_system(instance);

        logger.info("Successfully initialized %s to MainPuzzleSystem", get_system_name());
    }

    /**
     * @brief Initialize the Puzzle System with controllers and puzzle blocks (get a reference from the registry)
     *
     * @param a_priority
     * @param a_controllers
     * @param a_puzzle_blocks
     */
    void initialize(int a_priority, ComponentContainer<Controller>* a_controllers,
                    ComponentContainer<PuzzleBlock>* a_puzzle_blocks) {
        controllers = a_controllers;
        puzzle_blocks = a_puzzle_blocks;
        BasePuzzleSystem::initialize(a_priority);
    }

    void step(float dt) override {
        controllers->for_each([&](const Entity& entity, Controller& controller) {
            // TODO(Alex): Measure distance from player for optimziation
            handle_controller(dt, entity, controller);
        });
    }

    void disable_interactions(Controller& controller) {
        logger.info("Disabling interactions");
        for (const auto& block_entity : controller.children) {
            if (registry.interactables.has(block_entity)) {
                registry.interactables.remove(block_entity);
            }
        }
    }

    void enable_interactions(Controller& controller) {
        logger.info("Enabling interactions");
        for (const auto& block_entity : controller.children) {
            if (!registry.interactables.has(block_entity)) {
                registry.interactables.emplace(block_entity);
            }
        }
    }

    Controller& get_controller_from_puzzle_block(const Entity& entity) {
        const auto& transform = registry.transforms.get(entity);
        assert(transform.parent.id() != 0 && "Puzzle blocks should always have a parent controller");
        assert(controllers->has(transform.parent) && "Parent controller does not exist");
        return controllers->get(transform.parent);
    }

    virtual void handle_controller(float dt, const Entity& entity, Controller& controller) = 0;
    virtual Entity create_puzzle(const vec2& position) = 0;

    /**
     * @brief Get the system name object
     *
     * @return std::string
     */
    std::string get_system_name() override {
        return typeid(*this).name();
    }
};

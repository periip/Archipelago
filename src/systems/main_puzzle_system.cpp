#include "main_puzzle_system.hpp"

void MainPuzzleSystem::initialize(int a_priority) {
    logger = Logger("MainPuzzleSystem", LoggerCategory::Puzzle);
    GameSystem::initialize(a_priority);
}

void MainPuzzleSystem::step(float dt) {
    for (auto puzzle_system : puzzle_systems) {
        if (puzzle_system->is_enabled()) {
            puzzle_system->step(dt);
        }
    }
}

void MainPuzzleSystem::register_puzzle_system(BaseSystem* puzzle_system) {
    if (std::find(puzzle_systems.begin(), puzzle_systems.end(), puzzle_system) != puzzle_systems.end()) {
        logger.warn("System " + puzzle_system->get_system_name() + " is already registered in MainPuzzleSystem");
        return;
    }

    // We don't care the priority here
    puzzle_systems.push_back(puzzle_system);
}

void MainPuzzleSystem::complete_puzzle() {
    completed_puzzles++;
}

int MainPuzzleSystem::get_completed_puzzles() const {
    return completed_puzzles;
}

void MainPuzzleSystem::set_completed_puzzles(int count) {
    completed_puzzles = count;
}

std::string MainPuzzleSystem::get_system_name() {
    return "MainPuzzleSystem";
}

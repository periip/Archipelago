#include "game.hpp"

#include <systems/cutscene_system.hpp>
#include <systems/demo_system.hpp>
#include <systems/tile_repair_system.hpp>

#include "../render/ui/base_window.hpp"
#include "../render/ui/user_interface.hpp"
#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/registry.hpp"
#include "core/ecs/serialization.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/utilities.hpp"
#include "event.hpp"
#include "player.hpp"
#include "render/utilities.hpp"
#include "spawn_point_generator.hpp"
#include "systems/main_puzzle_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/puzzle/flashlight_puzzle_system.hpp"
#include "systems/puzzle/maze_system.hpp"
#include "systems/puzzle/moon_puzzle_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"

Game::Game() {
    logger = Logger("Game", LoggerCategory::Core);

    key_listener_id = on_key_pressed.listen(this, &Game::on_key);
}

void Game::on_key(const int key, int, const int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    if (g_player.dead()) {
        return;
    }

    switch (key) {
#if ARCHI_DEBUG
        case GLFW_KEY_F7:
            save(save_path("debug.json"));
            break;
        case GLFW_KEY_F8:
            load(save_path("debug.json"));
            break;
#endif
        case GLFW_KEY_ESCAPE:
            // make sure escape don't break the cutscene
            // mind that escape can also close windows now
            if (state != State::CUTSCENE && state != State::START_SCREEN && !BaseWindow::any_window_open()) {
                state = (state == State::PLAYING) ? State::PAUSED : State::PLAYING;
                logger.info("Game %s", (state == State::PLAYING) ? "resumed" : "paused");
            }
            break;
        default:
            break;
    }
}

bool Game::save(const std::string& path) {
    json data;

    // Serialize the game state
    json game_data;

    // Game state
    game_data["state"] = state;

    // World state
    game_data["world"] = world;
    game_data["physical_time"] = physical_time;
    game_data["time_scale"] = time_scale;

    // Tutorial state
    json tutorial_data;
    tutorial_data["tutorial_complete"] = tutorial_complete;
    tutorial_data["tutorial_goals"] = tutorial_goals;
    tutorial_data["axe_crafted"] = axe_crafted;
    tutorial_data["axe_chopped_log"] = axe_chopped_log;
    tutorial_data["axe_attack_hints_spawned"] = axe_attack_hints_spawned;
    tutorial_data["hotbar_scroll_hint_dismissed"] = hotbar_scroll_hint_dismissed;
    game_data["tutorial"] = tutorial_data;

    data["game"] = game_data;

    // map state
    json map_data;
    std::vector<json> struct_states = {};
    for (const auto& [name, entity] : Map::get_instance()->repair_structs) {
        json struct_state;
        if (!registry.repairables.has(entity)) {
            continue;
        }
        struct_state["status"] = registry.repairables.get(entity).repaired;
        struct_state["name"] = name;
        struct_states.push_back(struct_state);
    }

    map_data["struct_states"] = struct_states;
    data["map_data"] = map_data;

    // Serialize the player state
    json player_data;
    player_data["entity"] = g_player._entity;
    player_data["has_seen"] = g_player.has_seen;
    player_data["available_recipe"] = g_player.available_recipe;
    player_data["equipable_slots"] = g_player.equipable_slots;
    player_data["equipped_items"] = g_player.equipped_items;
    player_data["attack_cooldown_ms"] = g_player.attack_cooldown_ms;
    player_data["last_direction"] = g_player.last_direction;
    player_data["walk_path"] = g_player.walk_path;
    player_data["idle_path"] = g_player.idle_path;
    player_data["death_path"] = g_player.death_path;
    player_data["hotbar_slots"] = g_player.num_hotbar_slots;

    player_data["collected_notes"] = g_player.collected_notes;

    json visited_regions;
    for (const auto& [region, is_in] : g_player.is_in_region) {
        visited_regions[region] = is_in;
    }
    player_data["visited_regions"] = visited_regions;

    data["player"] = player_data;

    // Serialize all entities in the world
    json entities_json;
    for (const Entity& e : registry.saveables.entities) {
        for (const auto ci : registry.get_all_components()) {
            // Serialize any components this entity does have that are serializable
            if (const json j = ci->serialize(e); !j.is_null()) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = j;
            }
        }
    }
    data["entities"] = entities_json;

    // Save to the file!
    Config cfg(data);
    const bool saved = cfg.save(path);

    if (saved) {
        logger.info("Game saved to %s", path);
    } else {
        logger.error("Failed to save game to %s", path);
    }

    return true;
}

bool Game::load(const std::string& path) {
    MoonPuzzleSystem::get_instance();
    MusicMemoryPuzzleSystem::get_instance();
    MazeSystem::get_instance();
    FlashlightPuzzleSystem::get_instance();
    Config cfg(path);
    json data = cfg.to_json();

    if (data.is_null()) {
        logger.error("Failed to load game from %s: JSON is null", path);
        return false;
    }

    // Clear existing saveable entities
    const std::vector<Entity> to_remove = registry.saveables.entities;
    for (const Entity& e : to_remove) {
        registry.remove_all_components_of(e);
    }

    // Entities
    // Each saved entity is assigned a new entity which must be mapped from the old entity for components with entity
    // references to be deserialized properly. This requires two passes: one to create entities and populate the
    // mapping, and another to deserialize components using the mapping.
    std::unordered_map<unsigned int, Entity> id_map;
    g_load_id_map = &id_map;

    if (data.contains("entities")) {
        const json& entities_json = data["entities"];

        // First pass: Create entities and populate the mapping
        for (auto& [id_str, components] : entities_json.items()) {
            const unsigned int old_id = std::stoul(id_str);
            const Entity new_entity;  // Generates a new unique ID
            id_map[old_id] = new_entity;
        }

        // Second pass: Deserialize components
        auto all_containers = registry.get_all_components();
        for (auto& [id_str, components] : entities_json.items()) {
            const unsigned int old_id = std::stoul(id_str);
            const Entity new_entity = id_map[old_id];

            for (auto& [comp_name, comp_json] : components.items()) {
                if (comp_name == registry.static_transforms.get_component_name()) {
                    continue;
                }

                // Find the container for this component
                bool found = false;
                for (auto* container : all_containers) {
                    if (comp_name == container->get_component_name() &&
                        comp_name != registry.static_transforms.get_component_name()) {
                        container->deserialize(new_entity, comp_json);
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    logger.warn("Unknown component '%s' for entity %u during load", comp_name.c_str(), old_id);
                }
            }
        }

        // Third pass: Deserialize StaticTransform
        for (auto& [id_str, components] : entities_json.items()) {
            const unsigned int old_id = std::stoul(id_str);
            const Entity new_entity = id_map[old_id];
            // Special handle StaticTransform
            if (components.contains(registry.static_transforms.get_component_name())) {
                assert(registry.transforms.has(new_entity) &&
                       "Cannot find Transform component while instantiating StatcTransform component");
                registry.static_transforms.insert(new_entity,
                                                  {to_optimized_model_matrix(registry.transforms.get(new_entity))});
            }
        }
    }

    // Game state
    if (data.contains("game")) {
        const json& game_data = data["game"];
        world = game_data.value("world", WorldTime());
        physical_time = game_data.value("physical_time", 0.f);
        time_scale = game_data.value("time_scale", 1.f);
        state = game_data.value("state", State::PAUSED);

        if (game_data.contains("tutorial")) {
            // Delete any existing tutorial hint entities to prevent duplicates or orphaned hints
            for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
                registry.remove_all_components_of(
                    Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)].hint_entity);
            }

            const json& tutorial_data = game_data["tutorial"];
            tutorial_complete = tutorial_data.value("tutorial_complete", false);
            tutorial_goals = tutorial_data.value("tutorial_goals", std::map<TutorialGoalId, TutorialGoal>());
            axe_crafted = tutorial_data.value("axe_crafted", false);
            axe_chopped_log = tutorial_data.value("axe_chopped_log", false);
            axe_attack_hints_spawned = tutorial_data.value("axe_attack_hints_spawned", false);
            hotbar_scroll_hint_dismissed = tutorial_data.value("hotbar_scroll_hint_dismissed", false);

            // Respawn missing tutorial items
            for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
                auto& goal = tutorial_goals[static_cast<TutorialGoalId>(i)];
                goal.hint_entity = Entity();
                // We set all goals to not active and the tutorial system will retrigger them if they're not complete
                goal.active = false;
            }
            // Try to spawn WASD tutorial items
            DemoSystem::get_instance()->tutorial();
        }
    }

    // Player state
    if (data.contains("player")) {
        const json& player_data = data["player"];
        g_player.has_seen = player_data.value("has_seen", std::unordered_set<ItemType>());
        g_player.available_recipe = player_data.value("available_recipe", std::unordered_set<ItemType>());
        g_player.equipable_slots = player_data.value("equipable_slots", std::vector<ItemType>());
        g_player.equipped_items = player_data.value("equipped_items", std::vector<ItemType>());
        g_player.attack_cooldown_ms = player_data.value("attack_cooldown_ms", 0.f);
        g_player.last_direction = player_data.value("last_direction", glm::vec2{0.f, 1.f});
        g_player._entity = player_data["entity"];
        g_player.walk_path = player_data.value("walk_path", "character/character_orange_walking");
        g_player.idle_path = player_data.value("idle_path", "character/character_orange");
        g_player.death_path = player_data.value("death_path", "character/character_dead");
        g_player.set_num_hotbar_slots(player_data.value("hotbar_slots", 3));

        const std::vector<std::string> collected_notes = player_data["collected_notes"];

        for (const std::string& note_name : collected_notes) {
            g_player.add_note(note_name);
        }

        g_player.is_in_region.clear();
        const json visited_regions = player_data["visited_regions"];
        for (const auto& [region, is_in] : visited_regions.items()) {
            g_player.is_in_region[region] = is_in;
        }
    }

    if (data.contains("map_data")) {
        TileRepairSystem::get_instance()->reset_all();
        const json& map_data = data["map_data"];
        for (const auto& repair_struct : map_data["struct_states"]) {
            const std::string name = repair_struct["name"];
            const bool repair_state = repair_struct["status"];
            Map::get_instance()->update_repair_status(name, repair_state);
        }
    }

    // Reset the global mapping pointer
    g_load_id_map = nullptr;

    logger.info("Game loaded from %s", path);

    PhysicsSystem::get_instance()->recalculate_spatial_hash();

    return true;
}

void Game::new_game() {
    // Reset game state
    world = WorldTime();
    physical_time = 0.f;
    time_scale = 1.f;
    tutorial_complete = false;
    axe_crafted = false;
    axe_attack_hints_spawned = false;
    hotbar_scroll_hint_dismissed = false;
    TileRepairSystem::get_instance()->reset_all();

    // Reset player
    g_player.reset();
    // Reset UI windows
    RenderSystem::get_instance()->get_ui().reset_windows();
    // Reset notes
    while (registry.note_items.entities.size() > 0) {
        registry.remove_all_components_of(registry.note_items.entities.back());
    }

    // Reset repairable tiles in map
    // Map::get_instance()->reset();
    // Remove any active notifications
    registry.notifications.clear();
    // Reset puzzles
    MainPuzzleSystem::get_instance()->reset();
    // Reset spawn point generator
    // NOTE: SpawnPointGenerator must be reset before DemoSystem & CreatureSystem since it manages spawns
    SpawnPointGenerator::get_instance()->reset();
    // Reset tutorial and resource spawns
    CreatureSystem::get_instance()->reset();
    DemoSystem::get_instance()->reset();
    DemoSystem::get_instance()->spawn_resources();
    // Resets creature spawns
    // NOTE: CreatureSystem MUST come after DemoSystem because priority is given to resource spawns
    DemoSystem::get_instance()->spawn_world_objects();
    CreatureSystem::get_instance()->pre_spawn_creatures();
    // Reset cutscene(just in case) and its finished flags
    CutsceneSystem::get_instance()->reset();
    for (auto& [name, def] : cutscene_definitions) {
        def.finished = false;
    }
    CutsceneSystem::get_instance()->play("intro");
    // intro cutscene sets game state as playing
    // game->state = Game::State::PLAYING;

    PhysicsSystem::get_instance()->recalculate_spatial_hash();
}

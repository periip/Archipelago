#include "thirst_source_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "systems/vitals_system.hpp"

namespace {

struct ThirstSourceDef {
    const char* sprite;
    int         restore_amount;
    float       refill_cooldown_ms;  // 0 = infinite use, no cooldown
    float       proximity_radius;
    vec4        collision_box;       // x, y, w, h  from tileset objectgroup
};

constexpr ThirstSourceDef DEFINITIONS[] = {
    // WELL   tile objectgroup: x:5, y:0, w:11, h:15
    { "structures/well",      10,  0.f,           TILE_SIZE * 2.f, { 5.f, 0.f, 11.f, 15.f } },
    // WATER_BOX  merged foot AABB from tile ids 6/7: x:3, y:10, w:13, h:6
    { "structures/water_box",  5,  30.f * 1000.f, TILE_SIZE * 1.5f, { 3.f, 10.f, 13.f, 6.f } },
};

}  // namespace

ThirstSourceSystem::ThirstSourceSystem() {
    initialize(0);
}

void ThirstSourceSystem::initialize(int a_priority) {
    BaseSystem::initialize(a_priority);
    logger = Logger("ThirstSourceSystem", LoggerCategory::System);
}

void ThirstSourceSystem::step(float elapsed_ms) {
    registry.thirst_sources.for_each([&](const Entity& entity, ThirstSource& source) {
        tick_cooldown(elapsed_ms, source);

        if (registry.nearbys.has(entity)) {
            handle_interaction(entity, source);
        }
    });
}

void ThirstSourceSystem::tick_cooldown(float elapsed_ms, ThirstSource& source) {
    if (!source.is_depleted) return;

    source.cooldown_timer_ms -= elapsed_ms;
    if (source.cooldown_timer_ms <= 0.f) {
        source.is_depleted = false;
        logger.debug("Thirst source refilled");
    }
}

void ThirstSourceSystem::handle_interaction(const Entity& entity, ThirstSource& source) {
    if (source.is_depleted || !registry.interacteds.has(entity)) {
        return;
    }
    registry.interacteds.remove(entity);

    const Entity player = g_player.entity();
    if (!registry.vitals.has(player)) return;

    auto& vitals = registry.vitals.get(player);
    if (vitals.thirst < 0) return;

    // Don't waste the interaction if the player is already full
    if (vitals.thirst >= GlobalPlayer::MAX_THIRST) {
        logger.debug("Player tried to drink but thirst is full");
        return;
    }

    const int old_thirst = vitals.thirst;
    vitals.thirst = std::min(GlobalPlayer::MAX_THIRST, vitals.thirst + source.restore_amount);
    vitals.thirst_timer_ms = vitals.thirst_decay_time_ms;

    logger.info("Player drank: thirst %d -> %d", old_thirst, vitals.thirst);

    if (source.refill_cooldown_ms > 0.f) {
        source.is_depleted = true;
        source.cooldown_timer_ms = source.refill_cooldown_ms;
    }
}

Entity ThirstSourceSystem::create(ThirstSourceType type, const vec2& position) {
    const auto& def = DEFINITIONS[static_cast<int>(type)];

    auto entity = Entity();
    registry.thirst_sources.insert(entity, ThirstSource{def.restore_amount, def.refill_cooldown_ms});
    registry.transforms.emplace(entity, position, 0.f, vec2(1.f));
    registry.proximities.insert(entity, { def.proximity_radius });
    registry.sprites.insert(
        entity,
        SpriteHandler::create_sprite(def.sprite, LayerType::GROUND_OBJECTS, Anchors::CENTER));
    registry.saveables.emplace(entity);

    return entity;
}

std::string ThirstSourceSystem::get_system_name() {
    return "ThirstSourceSystem";
}
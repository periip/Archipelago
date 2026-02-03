#pragma once

#include "ecs/entity.hpp"
#include "core/ecs/components.hpp"
#include "singleton.hpp"

class GlobalPlayer : public Singleton<GlobalPlayer> {
    Entity _entity;
    Motion _motion;

public:
    Entity entity();
    Motion& motion();

    GlobalPlayer initialize();
    ~GlobalPlayer() override;

    static constexpr float MAX_VELOCITY = 10.f;
};

GlobalPlayer g_player = GlobalPlayer::get_instance()->initialize();
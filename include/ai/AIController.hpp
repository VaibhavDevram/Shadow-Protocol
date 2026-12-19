#pragma once

#include <vector>
#include "combat/BlackoutZone.hpp"
#include "core/Types.hpp"
#include "world/World.hpp"

namespace sp {

struct Enemy {
    int id = 1;
    std::string callsign;
    Vec2 pos;
    float angle = 0.0f; // radians
    float radius = 16.0f;
    float health = 100.0f;
    float maxHealth = 100.0f;
    float armour = 25.0f;
    float speed = 135.0f;
    bool alive = true;

    AIState state = AIState::Patrolling;
    AIPersonality personality = AIPersonality::Aggressive;
    WeaponInstance weapon;

    // Vision & Stealth Detection (0..1)
    float detection = 0.0f;
    float visionRange = 360.0f;
    float fovHalfAngleRad = 0.65f; // ~75 deg total cone
    Vec2 lastKnownTargetPos;
    bool hasTarget = false;

    // A* Path cache (recalculated periodically, never every frame!)
    std::vector<GridPos> path;
    int pathIndex = 0;
    float repathTimer = 0.0f;
    float stateTimer = 0.0f;
    float hitFlash = 0.0f;
};

struct AIUpdateOutput {
    bool wantsToShoot = false;
    Vec2 shootDir;
};

class AIController {
public:
    static bool canSeeTarget(const World& world, const Enemy& enemy, Vec2 targetPos, bool targetCrouching);

    static AIUpdateOutput updateEnemy(
        Enemy& enemy,
        float dt,
        const World& world,
        const BlackoutZone& zone,
        Vec2 playerPos,
        bool playerAlive,
        bool playerCrouching,
        const std::vector<SoundEvent>& recentSounds
    );
};

} // namespace sp

#include "ai/AIController.hpp"

#include <algorithm>
#include <cmath>
#include "pathfinding/Pathfinder.hpp"

namespace sp {

namespace {

float wrapAngle(float a) {
    constexpr float PI = 3.14159265f;
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

} // namespace

bool AIController::canSeeTarget(const World& world, const Enemy& enemy, Vec2 targetPos, bool targetCrouching) {
    const float effectiveRange = targetCrouching ? enemy.visionRange * 0.68f : enemy.visionRange;
    const Vec2 toTarget = targetPos - enemy.pos;
    const float dist = toTarget.length();
    if (dist > effectiveRange) return false;

    const float angleToTarget = std::atan2(toTarget.y, toTarget.x);
    const float diff = std::abs(wrapAngle(angleToTarget - enemy.angle));
    if (diff > enemy.fovHalfAngleRad && dist > 65.0f) return false;

    return world.hasLineOfSight(enemy.pos, targetPos);
}

AIUpdateOutput AIController::updateEnemy(
    Enemy& enemy,
    float dt,
    const World& world,
    const BlackoutZone& zone,
    Vec2 playerPos,
    bool playerAlive,
    bool playerCrouching,
    const std::vector<SoundEvent>& recentSounds
) {
    AIUpdateOutput out;
    if (!enemy.alive || enemy.health <= 0.0f) {
        enemy.alive = false;
        enemy.state = AIState::Dead;
        return out;
    }

    enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt * 4.0f);
    enemy.weapon.fireCooldown = std::max(0.0f, enemy.weapon.fireCooldown - dt);
    enemy.repathTimer -= dt;
    enemy.stateTimer += dt;

    // 1. Perception: Check vision cone + line of sight
    const bool seesPlayer = playerAlive && canSeeTarget(world, enemy, playerPos, playerCrouching);
    if (seesPlayer) {
        const float rate = playerCrouching ? 1.1f : 2.1f;
        enemy.detection = std::min(1.0f, enemy.detection + dt * rate);
        enemy.lastKnownTargetPos = playerPos;
        enemy.hasTarget = true;
    } else {
        enemy.detection = std::max(0.0f, enemy.detection - dt * 0.35f);
    }

    // 2. Perception: React to nearby gunfire / sprint sound events
    if (!seesPlayer) {
        for (const auto& s : recentSounds) {
            if (s.sourceId == enemy.id) continue;
            if (Vec2::distance(enemy.pos, s.pos) <= s.radius) {
                enemy.lastKnownTargetPos = s.pos;
                enemy.hasTarget = true;
                if (enemy.state == AIState::Patrolling || enemy.state == AIState::Idle || enemy.state == AIState::Looting) {
                    enemy.state = AIState::Investigating;
                    enemy.repathTimer = 0.0f;
                    enemy.stateTimer = 0.0f;
                }
                break;
            }
        }
    }

    // 3. Finite State Machine transitions
    const bool lowHealth = enemy.health < (enemy.personality == AIPersonality::Defensive ? 42.0f : 24.0f);
    const bool outsideZone = zone.isOutside(enemy.pos);
    const float distToPlayer = Vec2::distance(enemy.pos, playerPos);

    Vec2 moveGoal = enemy.pos;
    bool needPath = false;

    if (outsideZone) {
        // Priority survival: move back toward the safe zone center
        enemy.state = AIState::Retreating;
        moveGoal = zone.nextCenter();
        needPath = true;
    } else if (seesPlayer && enemy.detection >= 0.85f) {
        if (lowHealth) {
            enemy.state = AIState::Retreating;
            Vec2 away = (enemy.pos - playerPos).normalized();
            moveGoal = enemy.pos + away * 280.0f;
            needPath = true;
        } else if (distToPlayer <= enemy.weapon.def.range * 0.82f) {
            enemy.state = AIState::Attacking;
            // Face player & shoot
            const Vec2 dir = (playerPos - enemy.pos).normalized();
            enemy.angle = std::atan2(dir.y, dir.x);
            if (enemy.weapon.fireCooldown <= 0.0f) {
                out.wantsToShoot = true;
                out.shootDir = dir;
                enemy.weapon.fireCooldown = 1.0f / std::max(0.5f, enemy.weapon.def.fireRate * 0.55f);
            }
            // Slight strafe for Aggressive personality
            if (enemy.personality == AIPersonality::Aggressive && distToPlayer > 140.0f) {
                moveGoal = playerPos;
                needPath = true;
            }
        } else {
            enemy.state = AIState::Chasing;
            moveGoal = playerPos;
            needPath = true;
        }
    } else if (enemy.state == AIState::Investigating && enemy.hasTarget) {
        moveGoal = enemy.lastKnownTargetPos;
        needPath = true;
        if (Vec2::distance(enemy.pos, enemy.lastKnownTargetPos) < 48.0f || enemy.stateTimer > 6.5f) {
            enemy.state = AIState::Patrolling;
            enemy.hasTarget = false;
            enemy.stateTimer = 0.0f;
        }
    } else if (enemy.state == AIState::Chasing && enemy.hasTarget) {
        moveGoal = enemy.lastKnownTargetPos;
        needPath = true;
        if (Vec2::distance(enemy.pos, enemy.lastKnownTargetPos) < 48.0f || enemy.stateTimer > 7.0f) {
            enemy.state = AIState::Patrolling;
            enemy.hasTarget = false;
            enemy.stateTimer = 0.0f;
        }
    } else {
        enemy.state = (enemy.personality == AIPersonality::Scavenger) ? AIState::Looting : AIState::Patrolling;
        if (enemy.path.empty() || enemy.pathIndex >= static_cast<int>(enemy.path.size())) {
            moveGoal = zone.isOutside(world.extractionCenter())
                ? zone.center()
                : world.findRandomWalkablePoint(static_cast<unsigned int>(enemy.id * 131 + enemy.stateTimer * 17));
            needPath = true;
            enemy.repathTimer = 0.0f;
        }
    }

    // 4. Periodic A* pathfinding (avoids recalculating every frame)
    if (needPath && enemy.repathTimer <= 0.0f) {
        GridPos startG = world.worldToGrid(enemy.pos);
        GridPos goalG = world.worldToGrid(moveGoal);
        if (!world.isWalkable(goalG.x, goalG.y)) {
            goalG = world.worldToGrid(zone.center());
        }
        auto newPath = Pathfinder::findPath(
            World::GRID_W,
            World::GRID_H,
            startG,
            goalG,
            [&world](int gx, int gy) { return world.isWalkable(gx, gy); }
        );
        if (!newPath.empty()) {
            enemy.path = std::move(newPath);
            enemy.pathIndex = (enemy.path.size() > 1) ? 1 : 0;
        }
        enemy.repathTimer = (enemy.state == AIState::Chasing) ? 0.55f : 1.15f;
    }

    // 5. Follow cached A* waypoints
    if (enemy.pathIndex < static_cast<int>(enemy.path.size())) {
        Vec2 waypoint = world.gridToWorldCenter(enemy.path[enemy.pathIndex]);
        Vec2 toWp = waypoint - enemy.pos;
        const float dist = toWp.length();
        if (dist < 14.0f) {
            ++enemy.pathIndex;
        } else {
            Vec2 dir = toWp * (1.0f / dist);
            const float speedMult = (enemy.state == AIState::Chasing || enemy.state == AIState::Retreating) ? 1.12f : 0.85f;
            enemy.pos += dir * (enemy.speed * speedMult * dt);
            world.resolveCollision(enemy.pos, enemy.radius);
            if (!seesPlayer) {
                enemy.angle = std::atan2(dir.y, dir.x);
            }
        }
    }

    return out;
}

} // namespace sp

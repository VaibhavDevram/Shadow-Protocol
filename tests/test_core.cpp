#include <cassert>
#include <iostream>
#include <vector>

#include "ai/AIController.hpp"
#include "combat/BlackoutZone.hpp"
#include "core/Types.hpp"
#include "inventory/Inventory.hpp"
#include "pathfinding/Pathfinder.hpp"
#include "systems/Leaderboard.hpp"
#include "world/World.hpp"

using namespace sp;

static void testAStarPathfinding() {
    // 1. Straight open path
    auto straight = Pathfinder::findPath(10, 10, {1, 1}, {5, 1}, [](int, int) { return true; });
    assert(!straight.empty());
    assert(straight.front() == (GridPos{1, 1}));
    assert(straight.back() == (GridPos{5, 1}));

    // 2. Path around a vertical wall
    auto isWalkable = [](int x, int y) {
        if (x == 3 && y >= 0 && y <= 5) return false;
        return true;
    };
    auto around = Pathfinder::findPath(10, 10, {1, 2}, {5, 2}, isWalkable);
    assert(!around.empty());
    for (const auto& p : around) {
        assert(isWalkable(p.x, p.y));
    }

    // 3. No available path (goal walled off)
    auto walled = [](int x, int y) {
        return !(x == 5 && y == 4) && !(x == 5 && y == 6) && !(x == 4 && y == 5) && !(x == 6 && y == 5);
    };
    auto blocked = Pathfinder::findPath(10, 10, {1, 1}, {5, 5}, walled);
    assert(blocked.empty());

    // 4. Start equals goal
    auto same = Pathfinder::findPath(10, 10, {2, 2}, {2, 2}, [](int, int) { return true; });
    assert(same.size() == 1);

    // 5. Invalid coordinates
    auto invalid = Pathfinder::findPath(10, 10, {-1, 0}, {5, 5}, [](int, int) { return true; });
    assert(invalid.empty());

    std::cout << "[PASS] A* Pathfinding tests\n";
}

static void testInventorySystem() {
    auto defs = getDefaultWeapons();
    Inventory inv(3, 3);
    inv.reset(defs[0]); // Pistol

    assert(inv.weapons().size() == 1);
    assert(inv.medkits() == 1);

    // Add medkits up to max capacity (3)
    assert(inv.addMedkit(2));
    assert(inv.medkits() == 3);
    assert(!inv.addMedkit(1)); // Exceeds capacity

    // Use medkit heals player
    float hp = 50.0f;
    assert(inv.useMedkit(hp, 100.0f));
    assert(hp > 50.0f && hp <= 100.0f);
    assert(inv.medkits() == 2);

    // Adding weapons & switching
    inv.addWeapon(defs[1], 30); // AR
    assert(inv.weapons().size() == 2);
    assert(inv.selectWeapon(0));
    assert(inv.activeWeapon()->def.type == WeaponType::Pistol);
    assert(inv.nextWeapon());
    assert(inv.activeWeapon()->def.type == WeaponType::AssaultRifle);

    // Duplicate weapon adds reserve ammo instead of duplicating slot
    int before = inv.activeWeapon()->reserveAmmo;
    inv.addWeapon(defs[1], 28);
    assert(inv.weapons().size() == 2);
    assert(inv.activeWeapon()->reserveAmmo == before + 28);

    std::cout << "[PASS] Inventory system tests\n";
}

static void testCombatAndArmour() {
    float hp = 100.0f;
    float armour = 50.0f;
    float dealt = applyDamageWithArmour(50.0f, hp, armour);
    assert(dealt < 50.0f);
    assert(armour < 50.0f);
    assert(hp > 50.0f && hp < 100.0f);

    // Lethal damage drops health to 0 (never negative)
    applyDamageWithArmour(500.0f, hp, armour);
    assert(hp == 0.0f);
    assert(armour == 0.0f);

    std::cout << "[PASS] Combat & armour tests\n";
}

static void testBlackoutZone() {
    BlackoutZone zone;
    zone.reset({1500.0f, 1500.0f}, 1000.0f, 77);
    assert(!zone.isOutside({1500.0f, 1500.0f}));
    assert(zone.isOutside({2900.0f, 2900.0f}));
    assert(zone.phase() == 1);

    // Advance past phase 1 wait (20s) + shrink (22s)
    for (int i = 0; i < 45; ++i) {
        zone.update(1.0f);
    }
    assert(zone.phase() >= 2);
    assert(zone.radius() < 1000.0f);
    assert(zone.damagePerSecond() > 2.5f);

    std::cout << "[PASS] Blackout Zone tests\n";
}

static void testAIController() {
    World world;
    BlackoutZone zone;
    zone.reset({1500.0f, 1500.0f}, 1800.0f, 12);

    Enemy e;
    e.id = 1;
    e.pos = {1450.0f, 1450.0f};
    e.angle = 0.0f; // Looking +X
    e.weapon.def = getDefaultWeapons()[0];
    e.weapon.ammoInMag = 12;

    // Vision cone check
    assert(AIController::canSeeTarget(world, e, {1600.0f, 1450.0f}, false));
    assert(!AIController::canSeeTarget(world, e, {1200.0f, 1450.0f}, false)); // Behind enemy

    // Sound event triggers INVESTIGATING
    SoundEvent shot{0, {1500.0f, 1550.0f}, 500.0f, 0.0f};
    AIController::updateEnemy(e, 0.1f, world, zone, {2800.0f, 2800.0f}, true, false, {shot});
    assert(e.state == AIState::Investigating);

    // Death state transition
    e.health = 0.0f;
    AIController::updateEnemy(e, 0.1f, world, zone, {1600.0f, 1450.0f}, true, false, {});
    assert(!e.alive);
    assert(e.state == AIState::Dead);

    std::cout << "[PASS] AI Controller tests\n";
}

static void testLeaderboardSQLite() {
    const std::string tmpDb = "test_leaderboard.db";
    Leaderboard lb(tmpDb);
    assert(lb.init());
    assert(lb.recordMatch("Blackout", 3, 4, 1, 120.5f, 42));
    assert(lb.recordMatch("Blackout", 1, 9, 1, 210.0f, 58));
    auto top = lb.getTopEntries(2);
    assert(!top.empty());
    assert(top[0].kills >= top.back().kills);
    std::cout << "[PASS] SQLite Leaderboard tests\n";
}

int main() {
    testAStarPathfinding();
    testInventorySystem();
    testCombatAndArmour();
    testBlackoutZone();
    testAIController();
    testLeaderboardSQLite();
    std::cout << "ALL SHADOW PROTOCOL UNIT TESTS PASSED!\n";
    return 0;
}

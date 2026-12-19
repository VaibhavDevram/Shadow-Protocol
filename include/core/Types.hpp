#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace sp {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2& operator+=(const Vec2& o) {
        x += o.x;
        y += o.y;
        return *this;
    }

    float lengthSq() const { return x * x + y * y; }
    float length() const { return std::sqrt(lengthSq()); }

    Vec2 normalized() const {
        const float len = length();
        if (len < 1e-5f) return {0.0f, 0.0f};
        return {x / len, y / len};
    }

    static float distance(const Vec2& a, const Vec2& b) { return (a - b).length(); }
};

struct GridPos {
    int x = 0;
    int y = 0;

    bool operator==(const GridPos& o) const { return x == o.x && y == o.y; }
    bool operator!=(const GridPos& o) const { return !(*this == o); }
};

enum class GameState {
    MainMenu,
    Playing,
    Paused,
    Results
};

enum class GameMode {
    BlackoutSurvival,
    EndlessSurvival
};

enum class WeaponType {
    Pistol,
    AssaultRifle,
    SMG,
    Shotgun,
    Sniper
};

struct WeaponDef {
    WeaponType type = WeaponType::Pistol;
    std::string id;
    std::string name;
    float damage = 18.0f;
    int magSize = 12;
    float reloadTime = 1.2f;
    float fireRate = 4.0f;
    float range = 500.0f;
    float spreadDeg = 2.5f;
    float bulletSpeed = 950.0f;
    int pellets = 1;
    float soundRadius = 400.0f;
};

struct WeaponInstance {
    WeaponDef def;
    int ammoInMag = 0;
    int reserveAmmo = 0;
    float fireCooldown = 0.0f;
    float reloadTimer = 0.0f;
    bool reloading = false;
};

enum class LootType {
    Weapon,
    Ammo,
    Medkit,
    Armour
};

struct LootItem {
    int id = 0;
    LootType type = LootType::Ammo;
    WeaponType weaponType = WeaponType::Pistol;
    std::string name;
    int amount = 1;
    int rarity = 1; // 1 = common, 2 = rare, 3 = legendary
    Vec2 pos;
    bool collected = false;
};

struct Bullet {
    int ownerId = -1; // 0 = player, >0 = enemy
    Vec2 pos;
    Vec2 vel;
    Vec2 startPos;
    float maxRange = 600.0f;
    float damage = 20.0f;
    bool alive = true;
};

struct Particle {
    Vec2 pos;
    Vec2 vel;
    float life = 0.0f;
    float maxLife = 0.5f;
    float size = 3.0f;
    uint8_t r = 255, g = 200, b = 80;
};

struct SoundEvent {
    int sourceId = -1;
    Vec2 pos;
    float radius = 350.0f;
    float age = 0.0f;
};

enum class AIState {
    Idle,
    Looting,
    Patrolling,
    Investigating,
    Chasing,
    Attacking,
    Retreating,
    Dead
};

enum class AIPersonality {
    Aggressive,
    Defensive,
    Scavenger
};

enum class DetectionLevel {
    Hidden,
    Suspicious,
    Detected
};

struct MatchStats {
    bool victory = false;
    int placement = 12;
    int totalOperatives = 12;
    float survivalTime = 0.0f;
    int kills = 0;
    float damageDealt = 0.0f;
    float damageReceived = 0.0f;
    int itemsCollected = 0;
    int shotsFired = 0;
    int shotsHit = 0;
    int waveReached = 1;
};

inline const char* aiStateToString(AIState s) {
    switch (s) {
        case AIState::Idle: return "IDLE";
        case AIState::Looting: return "LOOTING";
        case AIState::Patrolling: return "PATROL";
        case AIState::Investigating: return "INVESTIGATE";
        case AIState::Chasing: return "CHASE";
        case AIState::Attacking: return "ATTACK";
        case AIState::Retreating: return "RETREAT";
        case AIState::Dead: return "DEAD";
    }
    return "UNKNOWN";
}

inline std::vector<WeaponDef> getDefaultWeapons() {
    return {
        {WeaponType::Pistol, "pistol", "P-9 Pulse Pistol", 18.0f, 12, 1.1f, 4.2f, 520.0f, 2.5f, 980.0f, 1, 360.0f},
        {WeaponType::AssaultRifle, "ar", "Viper AR-47", 24.0f, 28, 1.7f, 8.5f, 700.0f, 3.2f, 1180.0f, 1, 560.0f},
        {WeaponType::SMG, "smg", "Neon-X SMG", 13.0f, 32, 1.35f, 13.5f, 420.0f, 5.8f, 1000.0f, 1, 440.0f},
        {WeaponType::Shotgun, "shotgun", "Breacher SG-8", 14.0f, 6, 2.0f, 1.45f, 270.0f, 14.0f, 900.0f, 6, 650.0f},
        {WeaponType::Sniper, "sniper", "Spectre SR-9", 78.0f, 5, 2.4f, 0.78f, 1050.0f, 0.6f, 1550.0f, 1, 780.0f},
    };
}

inline float applyDamageWithArmour(float incomingDamage, float& health, float& armour) {
    // Armour absorbs 60% of incoming damage until depleted (1:1 pool)
    const float absorbed = std::min(armour, incomingDamage * 0.60f);
    armour -= absorbed;
    const float hpDamage = incomingDamage - absorbed;
    health = std::max(0.0f, health - hpDamage);
    return hpDamage;
}

} // namespace sp

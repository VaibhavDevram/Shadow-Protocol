#include "world/World.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace sp {

World::World() {
    buildNova7Map();
}

void World::setRect(int x0, int y0, int w, int h, TileType type) {
    for (int y = y0; y < y0 + h; ++y) {
        for (int x = x0; x < x0 + w; ++x) {
            if (x >= 0 && y >= 0 && x < GRID_W && y < GRID_H) {
                m_tiles[y * GRID_W + x] = type;
            }
        }
    }
}

void World::setHollowBuilding(int x0, int y0, int w, int h, int doorSide) {
    // Draws walls around a building with 2-tile wide doorways so players can enter and loot
    for (int x = x0; x < x0 + w; ++x) {
        if (x >= 0 && x < GRID_W) {
            if (y0 >= 0 && y0 < GRID_H) m_tiles[y0 * GRID_W + x] = TileType::Building;
            if (y0 + h - 1 >= 0 && y0 + h - 1 < GRID_H) m_tiles[(y0 + h - 1) * GRID_W + x] = TileType::Building;
        }
    }
    for (int y = y0; y < y0 + h; ++y) {
        if (y >= 0 && y < GRID_H) {
            if (x0 >= 0 && x0 < GRID_W) m_tiles[y * GRID_W + x0] = TileType::Building;
            if (x0 + w - 1 >= 0 && x0 + w - 1 < GRID_W) m_tiles[y * GRID_W + (x0 + w - 1)] = TileType::Building;
        }
    }
    const int mx = x0 + w / 2;
    const int my = y0 + h / 2;
    // Primary doorway + opposite exit for fair tactical movement
    if (doorSide == 0 || doorSide == 2) {
        setRect(mx - 1, y0, 2, 1, TileType::Floor);
        setRect(mx - 1, y0 + h - 1, 2, 1, TileType::Floor);
    } else {
        setRect(x0, my - 1, 1, 2, TileType::Floor);
        setRect(x0 + w - 1, my - 1, 1, 2, TileType::Floor);
    }
}

void World::buildNova7Map() {
    m_tiles.assign(GRID_W * GRID_H, TileType::Floor);
    m_regions.clear();

    // Outer perimeter containment wall
    setRect(0, 0, GRID_W, 1, TileType::Wall);
    setRect(0, GRID_H - 1, GRID_W, 1, TileType::Wall);
    setRect(0, 0, 1, GRID_H, TileType::Wall);
    setRect(GRID_W - 1, 0, 1, GRID_H, TileType::Wall);

    // Main cross-city arterial roads
    setRect(1, 28, GRID_W - 2, 4, TileType::Road);
    setRect(28, 1, 4, GRID_H - 2, TileType::Road);

    // Region 1: Neon District (Top-Left) — tight alleys, shops, close-range cover
    m_regions.push_back({"NEON DISTRICT", {750.0f, 750.0f}, 0, 220, 255});
    setHollowBuilding(5, 5, 7, 6, 0);
    setHollowBuilding(15, 5, 7, 7, 1);
    setHollowBuilding(5, 16, 8, 6, 2);
    setHollowBuilding(17, 17, 7, 6, 3);
    setRect(13, 12, 2, 2, TileType::Cover);
    setRect(10, 24, 3, 1, TileType::Cover);

    // Region 2: Industrial Zone (Top-Right) — warehouses, cargo containers, open lanes
    m_regions.push_back({"INDUSTRIAL ZONE", {2250.0f, 750.0f}, 255, 165, 40});
    setHollowBuilding(36, 5, 10, 7, 0);
    setHollowBuilding(49, 6, 6, 10, 1);
    setHollowBuilding(38, 17, 8, 6, 2);
    setRect(48, 20, 3, 2, TileType::Cover);
    setRect(34, 14, 2, 3, TileType::Cover);
    setRect(43, 13, 3, 2, TileType::Cover);

    // Region 3: Residential Area (Bottom-Left) — houses, apartments, loot pockets
    m_regions.push_back({"RESIDENTIAL", {750.0f, 2250.0f}, 170, 120, 255});
    setHollowBuilding(6, 36, 6, 6, 0);
    setHollowBuilding(16, 36, 7, 6, 1);
    setHollowBuilding(6, 47, 7, 6, 2);
    setHollowBuilding(17, 47, 6, 7, 3);
    setRect(13, 44, 2, 2, TileType::Cover);
    setRect(22, 41, 2, 2, TileType::Cover);

    // Region 4: Research Facility (Bottom-Right) — restricted labs, high-tier loot
    m_regions.push_back({"RESEARCH LAB", {2250.0f, 2250.0f}, 255, 70, 110});
    setHollowBuilding(37, 36, 9, 8, 0);
    setHollowBuilding(49, 36, 6, 8, 1);
    setHollowBuilding(38, 48, 10, 7, 2);
    setRect(47, 45, 2, 2, TileType::Cover);
    setRect(35, 45, 2, 2, TileType::Cover);

    // Region 5: Extraction Centre (Center)
    m_regions.push_back({"EXTRACTION HUB", {1500.0f, 1500.0f}, 80, 255, 160});
    setRect(26, 26, 8, 8, TileType::Extraction);
    // Four tactical corner cover blocks around the extraction pad
    setRect(25, 25, 2, 1, TileType::Cover);
    setRect(33, 25, 2, 1, TileType::Cover);
    setRect(25, 34, 2, 1, TileType::Cover);
    setRect(33, 34, 2, 1, TileType::Cover);
}

void World::spawnRandomLoot(unsigned int seed, int count) {
    m_loot.clear();
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> xDist(160.0f, WORLD_W - 160.0f);
    std::uniform_real_distribution<float> yDist(160.0f, WORLD_H - 160.0f);
    std::uniform_int_distribution<int> roll(0, 99);

    auto weapons = getDefaultWeapons();
    int idCounter = 1;

    for (int i = 0; i < count; ++i) {
        Vec2 p{1500.0f, 1500.0f};
        for (int tries = 0; tries < 25; ++tries) {
            Vec2 cand{xDist(rng), yDist(rng)};
            GridPos gp = worldToGrid(cand);
            if (isWalkable(gp.x, gp.y)) {
                p = cand;
                break;
            }
        }

        const int r = roll(rng);
        LootItem item;
        item.id = idCounter++;
        item.pos = p;
        item.collected = false;

        if (r < 32) {
            // Weapon pickup (Sniper is rare/legendary!)
            item.type = LootType::Weapon;
            const int wr = roll(rng);
            if (wr < 34) {
                item.weaponType = WeaponType::AssaultRifle;
                item.rarity = 2;
            } else if (wr < 62) {
                item.weaponType = WeaponType::SMG;
                item.rarity = 1;
            } else if (wr < 85) {
                item.weaponType = WeaponType::Shotgun;
                item.rarity = 2;
            } else {
                item.weaponType = WeaponType::Sniper;
                item.rarity = 3;
            }
            for (const auto& w : weapons) {
                if (w.type == item.weaponType) {
                    item.name = w.name;
                    item.amount = w.magSize * 2;
                }
            }
        } else if (r < 62) {
            item.type = LootType::Ammo;
            item.name = "Ammo Pack";
            item.amount = 24;
            item.rarity = 1;
        } else if (r < 84) {
            item.type = LootType::Medkit;
            item.name = "Nano Medkit";
            item.amount = 1;
            item.rarity = 2;
        } else {
            item.type = LootType::Armour;
            item.name = "Kevlar Plate";
            item.amount = 40;
            item.rarity = 2;
        }

        m_loot.push_back(item);
    }
}

TileType World::getTile(int gx, int gy) const {
    if (gx < 0 || gy < 0 || gx >= GRID_W || gy >= GRID_H) return TileType::Wall;
    return m_tiles[gy * GRID_W + gx];
}

bool World::isWalkable(int gx, int gy) const {
    const TileType t = getTile(gx, gy);
    return t == TileType::Floor || t == TileType::Road || t == TileType::Extraction;
}

bool World::blocksVision(int gx, int gy) const {
    const TileType t = getTile(gx, gy);
    return t == TileType::Wall || t == TileType::Building || t == TileType::Cover;
}

GridPos World::worldToGrid(Vec2 pos) const {
    return {
        std::clamp(static_cast<int>(pos.x / TILE_SIZE), 0, GRID_W - 1),
        std::clamp(static_cast<int>(pos.y / TILE_SIZE), 0, GRID_H - 1),
    };
}

Vec2 World::gridToWorldCenter(GridPos gp) const {
    return {
        gp.x * TILE_SIZE + TILE_SIZE * 0.5f,
        gp.y * TILE_SIZE + TILE_SIZE * 0.5f,
    };
}

bool World::isPointSolid(Vec2 pos) const {
    GridPos gp = worldToGrid(pos);
    return !isWalkable(gp.x, gp.y);
}

void World::resolveCollision(Vec2& pos, float radius) const {
    // Clamp inside world outer wall
    pos.x = std::clamp(pos.x, TILE_SIZE + radius, WORLD_W - TILE_SIZE - radius);
    pos.y = std::clamp(pos.y, TILE_SIZE + radius, WORLD_H - TILE_SIZE - radius);

    GridPos center = worldToGrid(pos);
    for (int gy = center.y - 1; gy <= center.y + 1; ++gy) {
        for (int gx = center.x - 1; gx <= center.x + 1; ++gx) {
            if (isWalkable(gx, gy)) continue;

            const float minX = gx * TILE_SIZE;
            const float minY = gy * TILE_SIZE;
            const float maxX = minX + TILE_SIZE;
            const float maxY = minY + TILE_SIZE;

            const float closestX = std::clamp(pos.x, minX, maxX);
            const float closestY = std::clamp(pos.y, minY, maxY);

            const float dx = pos.x - closestX;
            const float dy = pos.y - closestY;
            const float distSq = dx * dx + dy * dy;

            if (distSq < radius * radius) {
                const float dist = std::sqrt(distSq);
                if (dist > 1e-4f) {
                    const float push = radius - dist;
                    pos.x += (dx / dist) * push;
                    pos.y += (dy / dist) * push;
                } else {
                    pos.x += radius * 0.5f;
                }
            }
        }
    }
}

bool World::hasLineOfSight(Vec2 from, Vec2 to) const {
    const Vec2 delta = to - from;
    const float dist = delta.length();
    if (dist < 1.0f) return true;

    const float step = 12.0f;
    const int steps = static_cast<int>(dist / step);
    const Vec2 dir = delta * (1.0f / dist);

    for (int i = 1; i < steps; ++i) {
        const Vec2 sample = from + dir * (i * step);
        GridPos gp = worldToGrid(sample);
        if (blocksVision(gp.x, gp.y)) return false;
    }
    return true;
}

Vec2 World::findRandomWalkablePoint(unsigned int seed, float margin) const {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> xDist(margin, WORLD_W - margin);
    std::uniform_real_distribution<float> yDist(margin, WORLD_H - margin);
    for (int i = 0; i < 60; ++i) {
        Vec2 p{xDist(rng), yDist(rng)};
        GridPos gp = worldToGrid(p);
        if (isWalkable(gp.x, gp.y)) return p;
    }
    return extractionCenter();
}

} // namespace sp

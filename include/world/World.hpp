#pragma once

#include <string>
#include <vector>
#include "core/Types.hpp"

namespace sp {

enum class TileType : uint8_t {
    Floor = 0,
    Road = 1,
    Wall = 2,
    Building = 3,
    Cover = 4,
    Extraction = 5
};

struct RegionLabel {
    std::string name;
    Vec2 center;
    uint8_t r, g, b;
};

class World {
public:
    static constexpr int TILE_SIZE = 50;
    static constexpr int GRID_W = 60; // 60 * 50 = 3000 world units
    static constexpr int GRID_H = 60;
    static constexpr float WORLD_W = static_cast<float>(GRID_W * TILE_SIZE);
    static constexpr float WORLD_H = static_cast<float>(GRID_H * TILE_SIZE);

    World();

    void buildNova7Map();
    void spawnRandomLoot(unsigned int seed, int count = 58);

    TileType getTile(int gx, int gy) const;
    bool isWalkable(int gx, int gy) const;
    bool blocksVision(int gx, int gy) const;

    GridPos worldToGrid(Vec2 pos) const;
    Vec2 gridToWorldCenter(GridPos gp) const;

    // Resolves circle-vs-solid-tile collisions so characters never walk through walls
    void resolveCollision(Vec2& pos, float radius) const;

    // Simple raycast stepping check for enemy vision cones and bullets
    bool hasLineOfSight(Vec2 from, Vec2 to) const;
    bool isPointSolid(Vec2 pos) const;

    Vec2 findRandomWalkablePoint(unsigned int seed, float margin = 150.0f) const;
    Vec2 extractionCenter() const { return {WORLD_W * 0.5f, WORLD_H * 0.5f}; }

    const std::vector<RegionLabel>& regions() const { return m_regions; }
    std::vector<LootItem>& lootItems() { return m_loot; }
    const std::vector<LootItem>& lootItems() const { return m_loot; }

private:
    void setRect(int x0, int y0, int w, int h, TileType type);
    void setHollowBuilding(int x0, int y0, int w, int h, int doorSide);

    std::vector<TileType> m_tiles;
    std::vector<RegionLabel> m_regions;
    std::vector<LootItem> m_loot;
};

} // namespace sp

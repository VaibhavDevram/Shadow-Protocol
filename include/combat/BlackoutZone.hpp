#pragma once

#include "core/Types.hpp"

namespace sp {

class BlackoutZone {
public:
    void reset(Vec2 mapCenter, float initialRadius, unsigned int seed = 42);
    void update(float dt);

    bool isOutside(Vec2 pos) const;
    float damagePerSecond() const;

    Vec2 center() const { return m_center; }
    float radius() const { return m_radius; }
    Vec2 nextCenter() const { return m_nextCenter; }
    float nextRadius() const { return m_nextRadius; }
    int phase() const { return m_phase; }
    bool isShrinking() const { return m_shrinking; }
    float timer() const { return m_timer; }

private:
    void setupNextTarget();

    Vec2 m_center{1500.0f, 1500.0f};
    float m_radius = 1950.0f;

    Vec2 m_startCenter{1500.0f, 1500.0f};
    float m_startRadius = 1950.0f;

    Vec2 m_nextCenter{1500.0f, 1500.0f};
    float m_nextRadius = 1200.0f;

    int m_phase = 1;
    bool m_shrinking = false;
    float m_timer = 20.0f;
    float m_shrinkDuration = 22.0f;
    unsigned int m_seed = 42;
};

} // namespace sp

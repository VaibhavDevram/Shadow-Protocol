#include "combat/BlackoutZone.hpp"

#include <algorithm>
#include <random>

namespace sp {

void BlackoutZone::reset(Vec2 mapCenter, float initialRadius, unsigned int seed) {
    m_seed = seed;
    m_center = mapCenter;
    m_radius = initialRadius;
    m_startCenter = mapCenter;
    m_startRadius = initialRadius;
    m_phase = 1;
    m_shrinking = false;
    m_timer = 20.0f;
    setupNextTarget();
}

void BlackoutZone::setupNextTarget() {
    std::mt19937 rng(m_seed + static_cast<unsigned int>(m_phase * 97));
    const float nextRad = (m_phase >= 5) ? 95.0f : m_radius * 0.58f;
    const float maxShift = std::max(0.0f, (m_radius - nextRad) * 0.45f);
    std::uniform_real_distribution<float> dist(-maxShift, maxShift);

    m_nextRadius = nextRad;
    m_nextCenter = {
        std::clamp(m_center.x + dist(rng), 380.0f, 2620.0f),
        std::clamp(m_center.y + dist(rng), 380.0f, 2620.0f),
    };
}

void BlackoutZone::update(float dt) {
    if (m_phase > 5) return;

    m_timer -= dt;
    if (!m_shrinking) {
        if (m_timer <= 0.0f) {
            m_shrinking = true;
            m_startCenter = m_center;
            m_startRadius = m_radius;
            m_shrinkDuration = (m_phase >= 4) ? 16.0f : 22.0f;
            m_timer = m_shrinkDuration;
        }
    } else {
        const float t = std::clamp(1.0f - (m_timer / m_shrinkDuration), 0.0f, 1.0f);
        m_center = {
            m_startCenter.x + (m_nextCenter.x - m_startCenter.x) * t,
            m_startCenter.y + (m_nextCenter.y - m_startCenter.y) * t,
        };
        m_radius = m_startRadius + (m_nextRadius - m_startRadius) * t;

        if (m_timer <= 0.0f) {
            m_center = m_nextCenter;
            m_radius = m_nextRadius;
            m_shrinking = false;
            ++m_phase;
            if (m_phase <= 5) {
                m_timer = 15.0f;
                setupNextTarget();
            } else {
                m_timer = 0.0f;
            }
        }
    }
}

bool BlackoutZone::isOutside(Vec2 pos) const {
    return Vec2::distance(pos, m_center) > m_radius;
}

float BlackoutZone::damagePerSecond() const {
    switch (m_phase) {
        case 1: return 2.5f;
        case 2: return 4.5f;
        case 3: return 7.5f;
        case 4: return 11.0f;
        default: return 16.0f;
    }
}

} // namespace sp

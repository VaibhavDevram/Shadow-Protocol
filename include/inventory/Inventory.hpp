#pragma once

#include <vector>
#include "core/Types.hpp"

namespace sp {

class Inventory {
public:
    explicit Inventory(int maxMedkits = 4, int maxWeapons = 3);

    bool addWeapon(const WeaponDef& def, int reserveAmmo);
    bool addAmmo(int amount);
    bool addMedkit(int amount = 1);
    bool useMedkit(float& health, float maxHealth = 100.0f);

    bool selectWeapon(int index);
    bool nextWeapon();
    WeaponInstance* activeWeapon();
    const WeaponInstance* activeWeapon() const;

    const std::vector<WeaponInstance>& weapons() const { return m_weapons; }
    int activeIndex() const { return m_activeIndex; }
    int medkits() const { return m_medkits; }
    int maxMedkits() const { return m_maxMedkits; }
    int maxWeapons() const { return m_maxWeapons; }

    void reset(const WeaponDef& starterWeapon);

private:
    std::vector<WeaponInstance> m_weapons;
    int m_activeIndex = 0;
    int m_medkits = 0;
    int m_maxMedkits = 4;
    int m_maxWeapons = 3;
};

} // namespace sp

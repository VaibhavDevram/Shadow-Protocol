#include "inventory/Inventory.hpp"
#include <algorithm>

namespace sp {

Inventory::Inventory(int maxMedkits, int maxWeapons)
    : m_maxMedkits(maxMedkits), m_maxWeapons(maxWeapons) {}

void Inventory::reset(const WeaponDef& starterWeapon) {
    m_weapons.clear();
    m_medkits = 1;
    m_activeIndex = 0;
    addWeapon(starterWeapon, starterWeapon.magSize * 3);
}

bool Inventory::addWeapon(const WeaponDef& def, int reserveAmmo) {
    // If player already owns this weapon, grant reserve ammo instead of duplicating
    for (auto& w : m_weapons) {
        if (w.def.type == def.type) {
            w.reserveAmmo += reserveAmmo;
            return true;
        }
    }
    if (static_cast<int>(m_weapons.size()) >= m_maxWeapons) {
        // Replace active slot if it's the basic pistol or last slot
        m_weapons[m_activeIndex] = WeaponInstance{def, def.magSize, reserveAmmo, 0.0f, 0.0f, false};
        return true;
    }
    m_weapons.push_back(WeaponInstance{def, def.magSize, reserveAmmo, 0.0f, 0.0f, false});
    m_activeIndex = static_cast<int>(m_weapons.size()) - 1;
    return true;
}

bool Inventory::addAmmo(int amount) {
    if (m_weapons.empty() || amount <= 0) return false;
    for (auto& w : m_weapons) {
        w.reserveAmmo += amount;
    }
    return true;
}

bool Inventory::addMedkit(int amount) {
    if (amount <= 0 || m_medkits >= m_maxMedkits) return false;
    m_medkits = std::min(m_maxMedkits, m_medkits + amount);
    return true;
}

bool Inventory::useMedkit(float& health, float maxHealth) {
    if (m_medkits <= 0 || health >= maxHealth) return false;
    --m_medkits;
    health = std::min(maxHealth, health + 45.0f);
    return true;
}

bool Inventory::selectWeapon(int index) {
    if (index < 0 || index >= static_cast<int>(m_weapons.size())) return false;
    m_activeIndex = index;
    return true;
}

bool Inventory::nextWeapon() {
    if (m_weapons.size() <= 1) return false;
    m_activeIndex = (m_activeIndex + 1) % static_cast<int>(m_weapons.size());
    return true;
}

WeaponInstance* Inventory::activeWeapon() {
    if (m_weapons.empty()) return nullptr;
    return &m_weapons[m_activeIndex];
}

const WeaponInstance* Inventory::activeWeapon() const {
    if (m_weapons.empty()) return nullptr;
    return &m_weapons[m_activeIndex];
}

} // namespace sp

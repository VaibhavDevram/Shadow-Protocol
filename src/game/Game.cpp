#include "game/Game.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace sp {

namespace {

constexpr float PI = 3.14159265f;

std::vector<int16_t> synthTone(float startFreq, float endFreq, float durationSec, float noiseMix, unsigned int sampleRate = 22050) {
    const int n = static_cast<int>(durationSec * sampleRate);
    std::vector<int16_t> samples(n);
    std::mt19937 rng(123);
    std::uniform_real_distribution<float> noise(-1.0f, 1.0f);
    float phase = 0.0f;
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / n;
        const float env = (1.0f - t) * (1.0f - t);
        const float freq = startFreq + (endFreq - startFreq) * t;
        phase += 2.0f * PI * freq / sampleRate;
        const float val = ((1.0f - noiseMix) * std::sin(phase) + noiseMix * noise(rng)) * env * 0.45f;
        samples[i] = static_cast<int16_t>(std::clamp(val, -1.0f, 1.0f) * 32000.0f);
    }
    return samples;
}

std::string fmtTime(float sec) {
    const int total = std::max(0, static_cast<int>(sec));
    std::ostringstream oss;
    oss << (total / 60) << ":" << std::setw(2) << std::setfill('0') << (total % 60);
    return oss.str();
}

} // namespace

Game::Game()
    : m_window(sf::VideoMode({1280, 720}), "SHADOW PROTOCOL: LAST SIGNAL"),
      m_inventory(4, 3) {
    m_window.setFramerateLimit(60);
    m_worldView.setSize({1280.0f, 720.0f});
    m_uiView = m_window.getDefaultView();

    const char* fontPaths[] = {
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
    };
    for (const char* path : fontPaths) {
        if (m_font.openFromFile(path)) {
            m_hasFont = true;
            break;
        }
    }

    initAudio();

    // Load window icon & Main Menu logo
    sf::Image iconImg;
    if (iconImg.loadFromFile("assets/ui/icon_64.png") || iconImg.loadFromFile("../assets/ui/icon_64.png")) {
        m_window.setIcon(iconImg);
    }
    if (m_logoTexture.loadFromFile("assets/ui/logo.png") || m_logoTexture.loadFromFile("../assets/ui/logo.png")) {
        m_logoTexture.setSmooth(true);
        m_hasLogo = true;
    }

    m_weaponDefs = getDefaultWeapons();
    m_saveData = SaveSystem::load();
    m_leaderboard.init();
    m_topScores = m_leaderboard.getTopEntries(5);
}

void Game::initAudio() {
    auto shot = synthTone(280.0f, 55.0f, 0.11f, 0.65f);
    if (m_shotBuffer.loadFromSamples(shot.data(), shot.size(), 1, 22050, {sf::SoundChannel::Mono})) {
        m_shotSound.emplace(m_shotBuffer);
        m_shotSound->setVolume(45.0f);
    }
    auto hit = synthTone(160.0f, 70.0f, 0.08f, 0.35f);
    if (m_hitBuffer.loadFromSamples(hit.data(), hit.size(), 1, 22050, {sf::SoundChannel::Mono})) {
        m_hitSound.emplace(m_hitBuffer);
        m_hitSound->setVolume(55.0f);
    }
    auto loot = synthTone(520.0f, 920.0f, 0.14f, 0.05f);
    if (m_lootBuffer.loadFromSamples(loot.data(), loot.size(), 1, 22050, {sf::SoundChannel::Mono})) {
        m_lootSound.emplace(m_lootBuffer);
        m_lootSound->setVolume(40.0f);
    }
    auto reload = synthTone(360.0f, 640.0f, 0.09f, 0.15f);
    if (m_reloadBuffer.loadFromSamples(reload.data(), reload.size(), 1, 22050, {sf::SoundChannel::Mono})) {
        m_reloadSound.emplace(m_reloadBuffer);
        m_reloadSound->setVolume(38.0f);
    }
    // Subtle dark cyberpunk ambient bass pulse loop (2.0s)
    const unsigned int sr = 22050;
    const int n = sr * 2;
    std::vector<int16_t> amb(n);
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / sr;
        const float pulse = 0.5f + 0.5f * std::sin(2.0f * PI * 1.0f * t);
        const float val = (std::sin(2.0f * PI * 55.0f * t) * 0.55f + std::sin(2.0f * PI * 82.4f * t) * 0.3f) * pulse * 0.14f;
        amb[i] = static_cast<int16_t>(val * 32000.0f);
    }
    if (m_ambientBuffer.loadFromSamples(amb.data(), amb.size(), 1, sr, {sf::SoundChannel::Mono})) {
        m_ambientSound.emplace(m_ambientBuffer);
        m_ambientSound->setLooping(true);
        m_ambientSound->setVolume(28.0f);
        m_ambientSound->play();
    }
}

void Game::run() {
    sf::Clock clock;
    while (m_window.isOpen()) {
        float dt = clock.restart().asSeconds();
        dt = std::min(dt, 0.05f); // Clamp dt to avoid tunneling after pauses
        if (dt > 0.0001f) m_fps = m_fps * 0.9f + (1.0f / dt) * 0.1f;

        processEvents();
        update(dt);
        render();
    }
}

void Game::startNewMatch(GameMode mode) {
    m_mode = mode;
    ++m_matchSeed;
    m_world.buildNova7Map();
    m_world.spawnRandomLoot(m_matchSeed, 60);
    m_zone.reset(m_world.extractionCenter(), 1950.0f, m_matchSeed);

    m_playerPos = m_world.findRandomWalkablePoint(m_matchSeed + 13, 350.0f);
    m_playerHealth = 100.0f;
    m_playerArmour = 30.0f;
    m_playerStamina = 100.0f;
    m_playerCrouching = false;
    m_playerAlive = true;
    m_playerHitFlash = 0.0f;
    m_screenShake = 0.0f;
    m_muzzleFlashTimer = 0.0f;

    m_inventory.reset(m_weaponDefs[0]); // Start with Pulse Pistol
    m_bullets.clear();
    m_particles.clear();
    m_soundEvents.clear();

    m_wave = 1;
    m_waveBannerTimer = (mode == GameMode::EndlessSurvival) ? 2.5f : 0.0f;
    const int enemyCount = (mode == GameMode::BlackoutSurvival) ? 11 : 6;
    spawnEnemies(enemyCount);

    m_stats = MatchStats{};
    m_stats.totalOperatives = enemyCount + 1;
    m_stats.placement = m_stats.totalOperatives;
    m_state = GameState::Playing;
    m_worldView.setCenter({m_playerPos.x, m_playerPos.y});
}

void Game::spawnEnemies(int count) {
    m_enemies.clear();
    std::mt19937 rng(m_matchSeed + static_cast<unsigned int>(m_wave * 31));
    std::uniform_int_distribution<int> persRoll(0, 2);
    std::uniform_int_distribution<int> wepRoll(0, 3);

    for (int i = 0; i < count; ++i) {
        Enemy e;
        e.id = i + 1;
        e.callsign = "OP-" + std::to_string(10 + i);
        for (int tries = 0; tries < 25; ++tries) {
            Vec2 cand = m_world.findRandomWalkablePoint(rng(), 220.0f);
            if (Vec2::distance(cand, m_playerPos) > 420.0f) {
                e.pos = cand;
                break;
            }
        }
        e.personality = static_cast<AIPersonality>(persRoll(rng));
        const auto& wd = m_weaponDefs[wepRoll(rng)];
        e.weapon = WeaponInstance{wd, wd.magSize, wd.magSize * 4, 0.0f, 0.0f, false};
        e.health = (m_mode == GameMode::EndlessSurvival) ? (80.0f + m_wave * 10.0f) : 90.0f;
        e.maxHealth = e.health;
        e.armour = (m_mode == GameMode::EndlessSurvival) ? (10.0f + m_wave * 5.0f) : 20.0f;
        e.speed = 128.0f + static_cast<float>(i % 3) * 12.0f;
        e.alive = true;
        m_enemies.push_back(std::move(e));
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
            return;
        }
        if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            m_uiView.setSize({static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
            m_uiView.setCenter({resized->size.x * 0.5f, resized->size.y * 0.5f});
            m_worldView.setSize({static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
        }
        if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::F3) {
                m_debugMode = !m_debugMode;
            }
            if (m_state == GameState::MainMenu) {
                if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Num1) {
                    startNewMatch(GameMode::BlackoutSurvival);
                } else if (key->code == sf::Keyboard::Key::Num2) {
                    startNewMatch(GameMode::EndlessSurvival);
                } else if (key->code == sf::Keyboard::Key::Escape) {
                    m_window.close();
                }
            } else if (m_state == GameState::Playing) {
                if (key->code == sf::Keyboard::Key::Escape) {
                    m_state = GameState::Paused;
                } else if (key->code == sf::Keyboard::Key::R) {
                    if (auto* w = m_inventory.activeWeapon()) {
                        if (!w->reloading && w->ammoInMag < w->def.magSize && w->reserveAmmo > 0) {
                            w->reloading = true;
                            w->reloadTimer = w->def.reloadTime;
                            if (m_reloadSound) m_reloadSound->play();
                        }
                    }
                } else if (key->code == sf::Keyboard::Key::Q) {
                    m_inventory.nextWeapon();
                } else if (key->code == sf::Keyboard::Key::Num1) {
                    m_inventory.selectWeapon(0);
                } else if (key->code == sf::Keyboard::Key::Num2) {
                    m_inventory.selectWeapon(1);
                } else if (key->code == sf::Keyboard::Key::Num3) {
                    m_inventory.selectWeapon(2);
                } else if (key->code == sf::Keyboard::Key::H || key->code == sf::Keyboard::Key::E) {
                    if (m_inventory.useMedkit(m_playerHealth, 100.0f)) {
                        spawnParticles(m_playerPos, 10, 70, 255, 160, 90.0f);
                        if (m_lootSound) m_lootSound->play();
                    }
                } else if (key->code == sf::Keyboard::Key::C) {
                    m_playerCrouching = !m_playerCrouching;
                }
            } else if (m_state == GameState::Paused) {
                if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Enter) {
                    m_state = GameState::Playing;
                } else if (key->code == sf::Keyboard::Key::R) {
                    startNewMatch(m_mode);
                } else if (key->code == sf::Keyboard::Key::M) {
                    m_state = GameState::MainMenu;
                }
            } else if (m_state == GameState::Results) {
                if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::R) {
                    startNewMatch(m_mode);
                } else if (key->code == sf::Keyboard::Key::M || key->code == sf::Keyboard::Key::Escape) {
                    m_state = GameState::MainMenu;
                }
            }
        }
    }
}

void Game::update(float dt) {
    m_menuTime += dt;
    if (m_state != GameState::Playing) return;

    m_stats.survivalTime += dt;
    m_waveBannerTimer = std::max(0.0f, m_waveBannerTimer - dt);
    m_playerHitFlash = std::max(0.0f, m_playerHitFlash - dt * 4.0f);
    m_screenShake = std::max(0.0f, m_screenShake - dt * 28.0f);
    m_muzzleFlashTimer = std::max(0.0f, m_muzzleFlashTimer - dt);

    updatePlayer(dt);
    updateWeapons(dt);
    checkLootPickup();

    if (m_mode == GameMode::BlackoutSurvival) {
        m_zone.update(dt);
        if (m_playerAlive && m_zone.isOutside(m_playerPos)) {
            const float dmg = m_zone.damagePerSecond() * dt;
            m_playerHealth = std::max(0.0f, m_playerHealth - dmg);
            m_stats.damageReceived += dmg;
            m_playerHitFlash = 0.25f;
        }
    }

    int aliveEnemies = 0;
    for (auto& e : m_enemies) {
        if (!e.alive) continue;
        if (m_mode == GameMode::BlackoutSurvival && m_zone.isOutside(e.pos)) {
            e.health = std::max(0.0f, e.health - m_zone.damagePerSecond() * dt);
        }
        AIUpdateOutput out = AIController::updateEnemy(
            e, dt, m_world, m_zone, m_playerPos, m_playerAlive, m_playerCrouching, m_soundEvents
        );
        if (out.wantsToShoot) {
            fireWeapon(e.id, e.weapon, e.pos + out.shootDir * 20.0f, out.shootDir);
        }
        if (e.alive) ++aliveEnemies;
    }

    updateBullets(dt);
    updateParticles(dt);
    updateSoundEvents(dt);

    // Smooth camera follow + screen shake
    sf::Vector2f curCam = m_worldView.getCenter();
    const float lerp = std::min(1.0f, dt * 8.5f);
    Vec2 targetCam{
        curCam.x + (m_playerPos.x - curCam.x) * lerp,
        curCam.y + (m_playerPos.y - curCam.y) * lerp,
    };
    const float halfW = m_worldView.getSize().x * 0.5f;
    const float halfH = m_worldView.getSize().y * 0.5f;
    targetCam.x = std::clamp(targetCam.x, halfW, World::WORLD_W - halfW);
    targetCam.y = std::clamp(targetCam.y, halfH, World::WORLD_H - halfH);

    if (m_screenShake > 0.1f) {
        static std::mt19937 rng(99);
        std::uniform_real_distribution<float> jitter(-m_screenShake, m_screenShake);
        targetCam.x += jitter(rng);
        targetCam.y += jitter(rng);
    }
    m_worldView.setCenter({targetCam.x, targetCam.y});

    // Win / Loss / Next Wave checks
    if (m_playerHealth <= 0.0f) {
        m_playerAlive = false;
        m_stats.placement = aliveEnemies + 1;
        finishMatch(false);
    } else if (aliveEnemies == 0) {
        if (m_mode == GameMode::BlackoutSurvival) {
            m_stats.placement = 1;
            finishMatch(true);
        } else {
            ++m_wave;
            m_stats.waveReached = m_wave;
            m_waveBannerTimer = 2.5f;
            m_playerHealth = std::min(100.0f, m_playerHealth + 25.0f);
            m_inventory.addAmmo(30);
            spawnEnemies(5 + m_wave * 2);
        }
    }
}

void Game::updatePlayer(float dt) {
    Vec2 move{0.0f, 0.0f};
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) move.y -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) move.y += 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) move.x -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) move.x += 1.0f;

    const bool moving = move.lengthSq() > 0.0f;
    const bool wantsSprint = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) && moving && !m_playerCrouching && m_playerStamina > 5.0f;

    float speed = 215.0f;
    if (m_playerCrouching) {
        speed = 115.0f;
    } else if (wantsSprint) {
        speed = 310.0f;
        m_playerStamina = std::max(0.0f, m_playerStamina - 28.0f * dt);
    } else {
        m_playerStamina = std::min(100.0f, m_playerStamina + 18.0f * dt);
    }

    if (moving) {
        move = move.normalized();
        m_playerPos += move * (speed * dt);
        m_world.resolveCollision(m_playerPos, m_playerRadius);
        if (wantsSprint) {
            m_soundEvents.push_back({0, m_playerPos, 210.0f, 0.0f});
        }
    }

    // Mouse aiming in world coordinates
    const sf::Vector2i mousePx = sf::Mouse::getPosition(m_window);
    const sf::Vector2f mouseWorld = m_window.mapPixelToCoords(mousePx, m_worldView);
    m_playerAngle = std::atan2(mouseWorld.y - m_playerPos.y, mouseWorld.x - m_playerPos.x);
}

void Game::updateWeapons(float dt) {
    auto* w = m_inventory.activeWeapon();
    if (!w) return;

    w->fireCooldown = std::max(0.0f, w->fireCooldown - dt);
    if (w->reloading) {
        w->reloadTimer -= dt;
        if (w->reloadTimer <= 0.0f) {
            w->reloading = false;
            const int needed = w->def.magSize - w->ammoInMag;
            const int load = std::min(needed, w->reserveAmmo);
            w->ammoInMag += load;
            w->reserveAmmo -= load;
        }
        return;
    }

    if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && w->fireCooldown <= 0.0f) {
        if (w->ammoInMag > 0) {
            Vec2 dir{std::cos(m_playerAngle), std::sin(m_playerAngle)};
            fireWeapon(0, *w, m_playerPos + dir * 22.0f, dir);
            --w->ammoInMag;
            w->fireCooldown = 1.0f / w->def.fireRate;
            m_screenShake = std::max(m_screenShake, w->def.type == WeaponType::Shotgun ? 5.5f : 2.2f);
            m_muzzleFlashTimer = 0.055f;
            m_muzzlePos = m_playerPos + dir * 24.0f;
            if (m_shotSound) m_shotSound->play();
        } else if (w->reserveAmmo > 0) {
            w->reloading = true;
            w->reloadTimer = w->def.reloadTime;
        }
    }
}

void Game::fireWeapon(int ownerId, WeaponInstance& weapon, Vec2 origin, Vec2 dir) {
    static std::mt19937 rng(2098);
    const float baseAngle = std::atan2(dir.y, dir.x);
    const float spreadRad = weapon.def.spreadDeg * (PI / 180.0f);
    std::uniform_real_distribution<float> spread(-spreadRad, spreadRad);

    for (int i = 0; i < weapon.def.pellets; ++i) {
        const float a = baseAngle + spread(rng);
        Vec2 d{std::cos(a), std::sin(a)};
        Bullet b;
        b.ownerId = ownerId;
        b.pos = origin;
        b.startPos = origin;
        b.vel = d * weapon.def.bulletSpeed;
        b.maxRange = weapon.def.range;
        b.damage = weapon.def.damage;
        m_bullets.push_back(b);
    }
    if (ownerId == 0) ++m_stats.shotsFired;
    m_soundEvents.push_back({ownerId, origin, weapon.def.soundRadius, 0.0f});
}

void Game::updateBullets(float dt) {
    for (auto& b : m_bullets) {
        if (!b.alive) continue;
        b.pos += b.vel * dt;
        if (Vec2::distance(b.pos, b.startPos) > b.maxRange || m_world.isPointSolid(b.pos)) {
            b.alive = false;
            spawnParticles(b.pos, 5, 255, 190, 90, 140.0f);
            continue;
        }

        if (b.ownerId != 0 && m_playerAlive) {
            if (Vec2::distance(b.pos, m_playerPos) <= m_playerRadius + 3.0f) {
                const float dmg = applyDamageWithArmour(b.damage, m_playerHealth, m_playerArmour);
                m_stats.damageReceived += dmg;
                m_playerHitFlash = 0.65f;
                m_screenShake = std::max(m_screenShake, 4.0f);
                b.alive = false;
                spawnParticles(b.pos, 7, 255, 65, 95, 160.0f);
                if (m_hitSound) m_hitSound->play();
                continue;
            }
        }

        for (auto& e : m_enemies) {
            if (!e.alive || b.ownerId == e.id) continue;
            if (Vec2::distance(b.pos, e.pos) <= e.radius + 3.0f) {
                const float dmg = applyDamageWithArmour(b.damage, e.health, e.armour);
                e.hitFlash = 0.8f;
                e.detection = 1.0f;
                e.lastKnownTargetPos = b.startPos;
                e.hasTarget = true;
                b.alive = false;
                spawnParticles(b.pos, 8, 255, 90, 120, 170.0f);
                if (b.ownerId == 0) {
                    ++m_stats.shotsHit;
                    m_stats.damageDealt += dmg;
                    if (m_hitSound) m_hitSound->play();
                }
                if (e.health <= 0.0f) {
                    e.alive = false;
                    e.state = AIState::Dead;
                    spawnParticles(e.pos, 18, 255, 120, 40, 240.0f);
                    if (b.ownerId == 0) ++m_stats.kills;
                }
                break;
            }
        }
    }

    m_bullets.erase(
        std::remove_if(m_bullets.begin(), m_bullets.end(), [](const Bullet& b) { return !b.alive; }),
        m_bullets.end()
    );
}

void Game::checkLootPickup() {
    for (auto& item : m_world.lootItems()) {
        if (item.collected) continue;
        if (Vec2::distance(m_playerPos, item.pos) <= 32.0f) {
            bool picked = false;
            if (item.type == LootType::Weapon) {
                for (const auto& wd : m_weaponDefs) {
                    if (wd.type == item.weaponType) {
                        picked = m_inventory.addWeapon(wd, item.amount);
                        break;
                    }
                }
            } else if (item.type == LootType::Ammo) {
                picked = m_inventory.addAmmo(item.amount);
            } else if (item.type == LootType::Medkit) {
                picked = m_inventory.addMedkit(item.amount);
            } else if (item.type == LootType::Armour && m_playerArmour < 100.0f) {
                m_playerArmour = std::min(100.0f, m_playerArmour + static_cast<float>(item.amount));
                picked = true;
            }
            if (picked) {
                item.collected = true;
                ++m_stats.itemsCollected;
                spawnParticles(item.pos, 8, 80, 220, 255, 100.0f);
                if (m_lootSound) m_lootSound->play();
            }
        }
    }
}

void Game::updateParticles(float dt) {
    for (auto& p : m_particles) {
        p.pos += p.vel * dt;
        p.life -= dt;
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(), [](const Particle& p) { return p.life <= 0.0f; }),
        m_particles.end()
    );
}

void Game::updateSoundEvents(float dt) {
    for (auto& s : m_soundEvents) s.age += dt;
    m_soundEvents.erase(
        std::remove_if(m_soundEvents.begin(), m_soundEvents.end(), [](const SoundEvent& s) { return s.age > 0.6f; }),
        m_soundEvents.end()
    );
}

void Game::spawnParticles(Vec2 pos, int count, uint8_t r, uint8_t g, uint8_t b, float speed) {
    if (m_particles.size() > 350) return;
    static std::mt19937 rng(777);
    std::uniform_real_distribution<float> ang(0.0f, 2.0f * PI);
    std::uniform_real_distribution<float> spd(0.3f, 1.0f);
    for (int i = 0; i < count; ++i) {
        const float a = ang(rng);
        const float s = speed * spd(rng);
        m_particles.push_back({pos, {std::cos(a) * s, std::sin(a) * s}, 0.28f, 0.28f, 3.2f, r, g, b});
    }
}

void Game::finishMatch(bool victory) {
    m_stats.victory = victory;
    m_stats.waveReached = m_wave;
    m_state = GameState::Results;

    ++m_saveData.totalMatches;
    if (victory) ++m_saveData.totalWins;
    m_saveData.totalKills += m_stats.kills;
    if (m_wave > m_saveData.bestWave) m_saveData.bestWave = m_wave;
    SaveSystem::save(m_saveData);

    const int acc = (m_stats.shotsFired > 0) ? (m_stats.shotsHit * 100 / m_stats.shotsFired) : 0;
    m_leaderboard.recordMatch(
        m_mode == GameMode::BlackoutSurvival ? "Blackout" : "Endless",
        m_stats.placement,
        m_stats.kills,
        m_wave,
        m_stats.survivalTime,
        acc
    );
    m_topScores = m_leaderboard.getTopEntries(5);
}

void Game::render() {
    m_window.clear(sf::Color(9, 12, 22));

    if (m_state == GameState::MainMenu) {
        m_window.setView(m_uiView);
        renderMainMenu();
    } else {
        m_window.setView(m_worldView);
        renderWorld();
        renderVisionCones();
        renderLoot();
        renderEntities();
        if (m_mode == GameMode::BlackoutSurvival) renderBlackoutZone();
        if (m_debugMode) renderDebugOverlay();

        m_window.setView(m_uiView);
        renderHUD();
        renderMinimap();
        if (m_state == GameState::Paused) renderPauseOverlay();
        if (m_state == GameState::Results) renderResultsOverlay();
    }

    m_window.display();
}

void Game::renderWorld() {
    const sf::Vector2f cc = m_worldView.getCenter();
    const sf::Vector2f cs = m_worldView.getSize();
    const int x0 = std::max(0, static_cast<int>((cc.x - cs.x * 0.55f) / World::TILE_SIZE));
    const int y0 = std::max(0, static_cast<int>((cc.y - cs.y * 0.55f) / World::TILE_SIZE));
    const int x1 = std::min(World::GRID_W - 1, static_cast<int>((cc.x + cs.x * 0.55f) / World::TILE_SIZE) + 1);
    const int y1 = std::min(World::GRID_H - 1, static_cast<int>((cc.y + cs.y * 0.55f) / World::TILE_SIZE) + 1);

    sf::RectangleShape tile({static_cast<float>(World::TILE_SIZE), static_cast<float>(World::TILE_SIZE)});
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            tile.setPosition({static_cast<float>(x * World::TILE_SIZE), static_cast<float>(y * World::TILE_SIZE)});
            const TileType t = m_world.getTile(x, y);
            switch (t) {
                case TileType::Floor:
                    tile.setFillColor(((x + y) % 2 == 0) ? sf::Color(18, 24, 38) : sf::Color(20, 27, 42));
                    tile.setOutlineThickness(0.0f);
                    break;
                case TileType::Road:
                    tile.setFillColor(sf::Color(30, 36, 52));
                    tile.setOutlineThickness(0.0f);
                    break;
                case TileType::Wall:
                    tile.setFillColor(sf::Color(55, 28, 70));
                    tile.setOutlineThickness(1.0f);
                    tile.setOutlineColor(sf::Color(135, 65, 200));
                    break;
                case TileType::Building:
                    tile.setFillColor(sf::Color(28, 38, 62));
                    tile.setOutlineThickness(1.2f);
                    tile.setOutlineColor(sf::Color(0, 195, 255));
                    break;
                case TileType::Cover:
                    tile.setFillColor(sf::Color(52, 62, 82));
                    tile.setOutlineThickness(1.0f);
                    tile.setOutlineColor(sf::Color(255, 165, 50));
                    break;
                case TileType::Extraction:
                    tile.setFillColor(sf::Color(16, 48, 44));
                    tile.setOutlineThickness(1.0f);
                    tile.setOutlineColor(sf::Color(60, 235, 155));
                    break;
            }
            m_window.draw(tile);
        }
    }

    if (m_hasFont) {
        for (const auto& reg : m_world.regions()) {
            sf::Text lbl(m_font, reg.name, 18);
            lbl.setFillColor(sf::Color(reg.r, reg.g, reg.b, 85));
            lbl.setPosition({reg.center.x - 80.0f, reg.center.y - 10.0f});
            m_window.draw(lbl);
        }
    }
}

void Game::renderVisionCones() {
    for (const auto& e : m_enemies) {
        if (!e.alive) continue;
        sf::VertexArray cone(sf::PrimitiveType::TriangleFan, 10);
        const sf::Color c = (e.detection > 0.7f)
            ? sf::Color(255, 50, 75, 52)
            : (e.detection > 0.1f ? sf::Color(255, 190, 40, 42) : sf::Color(0, 210, 255, 26));
        cone[0].position = {e.pos.x, e.pos.y};
        cone[0].color = c;
        for (int i = 0; i <= 8; ++i) {
            const float a = e.angle - e.fovHalfAngleRad + (2.0f * e.fovHalfAngleRad * i / 8.0f);
            cone[i + 1].position = {e.pos.x + std::cos(a) * e.visionRange * 0.75f, e.pos.y + std::sin(a) * e.visionRange * 0.75f};
            cone[i + 1].color = sf::Color(c.r, c.g, c.b, 0);
        }
        m_window.draw(cone);
    }
}

void Game::renderLoot() {
    for (const auto& item : m_world.lootItems()) {
        if (item.collected) continue;
        sf::CircleShape dot(item.type == LootType::Weapon ? 9.0f : 7.0f);
        dot.setOrigin({dot.getRadius(), dot.getRadius()});
        dot.setPosition({item.pos.x, item.pos.y});
        if (item.type == LootType::Medkit) dot.setFillColor(sf::Color(55, 235, 130));
        else if (item.type == LootType::Armour) dot.setFillColor(sf::Color(70, 175, 255));
        else if (item.type == LootType::Ammo) dot.setFillColor(sf::Color(250, 204, 21));
        else dot.setFillColor(item.rarity == 3 ? sf::Color(255, 90, 200) : sf::Color(255, 145, 50));
        dot.setOutlineThickness(2.0f);
        dot.setOutlineColor(sf::Color::White);
        m_window.draw(dot);
    }
}

void Game::renderEntities() {
    // Bullets
    for (const auto& b : m_bullets) {
        sf::CircleShape bc(b.ownerId == 0 ? 3.5f : 3.0f);
        bc.setOrigin({bc.getRadius(), bc.getRadius()});
        bc.setPosition({b.pos.x, b.pos.y});
        bc.setFillColor(b.ownerId == 0 ? sf::Color(254, 240, 138) : sf::Color(255, 80, 110));
        m_window.draw(bc);
    }

    // Muzzle flash
    if (m_muzzleFlashTimer > 0.0f) {
        sf::CircleShape mf(12.0f);
        mf.setOrigin({12.0f, 12.0f});
        mf.setPosition({m_muzzlePos.x, m_muzzlePos.y});
        mf.setFillColor(sf::Color(255, 230, 110, 200));
        m_window.draw(mf);
    }

    // Enemies — tactical operative silhouettes + suspicion icons
    for (const auto& e : m_enemies) {
        if (!e.alive) continue;
        // Shoulders
        sf::RectangleShape shoulders({18.0f, 32.0f});
        shoulders.setOrigin({9.0f, 16.0f});
        shoulders.setPosition({e.pos.x, e.pos.y});
        shoulders.setRotation(sf::radians(e.angle));
        shoulders.setFillColor(e.hitFlash > 0.1f ? sf::Color::White : sf::Color(150, 28, 60));
        shoulders.setOutlineThickness(1.5f);
        shoulders.setOutlineColor(sf::Color(255, 110, 145));
        m_window.draw(shoulders);

        // Helmet
        sf::CircleShape body(11.0f);
        body.setOrigin({11.0f, 11.0f});
        body.setPosition({e.pos.x, e.pos.y});
        body.setFillColor(e.hitFlash > 0.1f ? sf::Color::White : sf::Color(225, 45, 90));
        body.setOutlineThickness(1.5f);
        body.setOutlineColor(sf::Color(255, 185, 195));
        m_window.draw(body);

        // Visor glow
        sf::CircleShape visor(4.0f);
        visor.setOrigin({4.0f, 4.0f});
        visor.setPosition({e.pos.x + std::cos(e.angle) * 6.0f, e.pos.y + std::sin(e.angle) * 6.0f});
        visor.setFillColor(sf::Color(255, 220, 90));
        m_window.draw(visor);

        // Enemy gun barrel
        sf::RectangleShape barrel({22.0f, 5.0f});
        barrel.setOrigin({0.0f, 2.5f});
        barrel.setPosition({e.pos.x, e.pos.y});
        barrel.setRotation(sf::radians(e.angle));
        barrel.setFillColor(sf::Color(215, 225, 240));
        m_window.draw(barrel);

        // Small enemy HP bar
        sf::RectangleShape hpBg({32.0f, 4.0f});
        hpBg.setPosition({e.pos.x - 16.0f, e.pos.y - 26.0f});
        hpBg.setFillColor(sf::Color(20, 20, 30));
        m_window.draw(hpBg);
        sf::RectangleShape hpFg({32.0f * (e.health / e.maxHealth), 4.0f});
        hpFg.setPosition({e.pos.x - 16.0f, e.pos.y - 26.0f});
        hpFg.setFillColor(sf::Color(255, 65, 95));
        m_window.draw(hpFg);

        // Suspicion / Alert indicator (! / ?)
        if (m_hasFont && e.detection > 0.15f) {
            sf::Text alert(m_font, e.detection >= 0.8f ? "!" : "?", 18);
            alert.setFillColor(e.detection >= 0.8f ? sf::Color(255, 55, 75) : sf::Color(250, 204, 21));
            alert.setPosition({e.pos.x - 5.0f, e.pos.y - 48.0f});
            m_window.draw(alert);
        }
    }

    // Player — tactical cyber-operative silhouette
    if (m_playerAlive) {
        sf::RectangleShape pShoulders({18.0f, 32.0f});
        pShoulders.setOrigin({9.0f, 16.0f});
        pShoulders.setPosition({m_playerPos.x, m_playerPos.y});
        pShoulders.setRotation(sf::radians(m_playerAngle));
        pShoulders.setFillColor(m_playerHitFlash > 0.1f ? sf::Color(255, 80, 80) : sf::Color(15, 110, 145));
        pShoulders.setOutlineThickness(m_playerCrouching ? 2.5f : 1.5f);
        pShoulders.setOutlineColor(m_playerCrouching ? sf::Color(192, 132, 252) : sf::Color(56, 189, 248));
        m_window.draw(pShoulders);

        sf::CircleShape pBody(11.5f);
        pBody.setOrigin({11.5f, 11.5f});
        pBody.setPosition({m_playerPos.x, m_playerPos.y});
        pBody.setFillColor(m_playerHitFlash > 0.1f ? sf::Color(255, 90, 90) : sf::Color(0, 220, 255));
        pBody.setOutlineThickness(2.0f);
        pBody.setOutlineColor(sf::Color::White);
        m_window.draw(pBody);

        sf::CircleShape pVisor(4.2f);
        pVisor.setOrigin({4.2f, 4.2f});
        pVisor.setPosition({m_playerPos.x + std::cos(m_playerAngle) * 6.5f, m_playerPos.y + std::sin(m_playerAngle) * 6.5f});
        pVisor.setFillColor(sf::Color(250, 204, 21));
        m_window.draw(pVisor);

        sf::RectangleShape pBarrel({25.0f, 5.5f});
        pBarrel.setOrigin({0.0f, 2.75f});
        pBarrel.setPosition({m_playerPos.x, m_playerPos.y});
        pBarrel.setRotation(sf::radians(m_playerAngle));
        pBarrel.setFillColor(sf::Color(250, 204, 21));
        m_window.draw(pBarrel);
    }

    // Particles
    for (const auto& p : m_particles) {
        sf::CircleShape dot(p.size);
        dot.setOrigin({p.size, p.size});
        dot.setPosition({p.pos.x, p.pos.y});
        const uint8_t alpha = static_cast<uint8_t>(std::clamp(p.life / p.maxLife, 0.0f, 1.0f) * 255.0f);
        dot.setFillColor(sf::Color(p.r, p.g, p.b, alpha));
        m_window.draw(dot);
    }
}

void Game::renderBlackoutZone() {
    sf::CircleShape nextC(m_zone.nextRadius(), 64);
    nextC.setOrigin({m_zone.nextRadius(), m_zone.nextRadius()});
    nextC.setPosition({m_zone.nextCenter().x, m_zone.nextCenter().y});
    nextC.setFillColor(sf::Color::Transparent);
    nextC.setOutlineThickness(2.0f);
    nextC.setOutlineColor(sf::Color(255, 255, 255, 110));
    m_window.draw(nextC);

    sf::CircleShape curC(m_zone.radius(), 64);
    curC.setOrigin({m_zone.radius(), m_zone.radius()});
    curC.setPosition({m_zone.center().x, m_zone.center().y});
    curC.setFillColor(sf::Color::Transparent);
    curC.setOutlineThickness(5.0f);
    curC.setOutlineColor(sf::Color(255, 45, 95, 220));
    m_window.draw(curC);
}

void Game::renderDebugOverlay() {
    for (const auto& e : m_enemies) {
        if (!e.alive || e.path.empty()) continue;
        sf::VertexArray line(sf::PrimitiveType::LineStrip, e.path.size());
        for (size_t i = 0; i < e.path.size(); ++i) {
            Vec2 wc = m_world.gridToWorldCenter(e.path[i]);
            line[i].position = {wc.x, wc.y};
            line[i].color = sf::Color(250, 204, 21, 180);
        }
        m_window.draw(line);
        if (m_hasFont) {
            sf::Text st(m_font, aiStateToString(e.state), 11);
            st.setFillColor(sf::Color::Yellow);
            st.setPosition({e.pos.x - 20.0f, e.pos.y + 18.0f});
            m_window.draw(st);
        }
    }
}

void Game::renderHUD() {
    if (!m_hasFont) return;
    const sf::Vector2f sz = m_uiView.getSize();

    // Bottom-left Health / Armour / Stamina panel
    sf::RectangleShape panel({290.0f, 92.0f});
    panel.setPosition({18.0f, sz.y - 110.0f});
    panel.setFillColor(sf::Color(10, 14, 26, 220));
    panel.setOutlineThickness(1.5f);
    panel.setOutlineColor(sf::Color(0, 210, 255, 160));
    m_window.draw(panel);

    auto drawBar = [&](float y, float val, float maxVal, sf::Color col, const std::string& label) {
        sf::RectangleShape bg({190.0f, 12.0f});
        bg.setPosition({98.0f, y});
        bg.setFillColor(sf::Color(30, 38, 56));
        m_window.draw(bg);
        sf::RectangleShape fg({190.0f * std::clamp(val / maxVal, 0.0f, 1.0f), 12.0f});
        fg.setPosition({98.0f, y});
        fg.setFillColor(col);
        m_window.draw(fg);
        sf::Text txt(m_font, label, 12);
        txt.setFillColor(sf::Color(220, 230, 245));
        txt.setPosition({28.0f, y - 2.0f});
        m_window.draw(txt);
    };

    drawBar(sz.y - 96.0f, m_playerHealth, 100.0f, sf::Color(40, 225, 130), "HP  " + std::to_string(static_cast<int>(m_playerHealth)));
    drawBar(sz.y - 72.0f, m_playerArmour, 100.0f, sf::Color(60, 175, 255), "ARM " + std::to_string(static_cast<int>(m_playerArmour)));
    drawBar(sz.y - 48.0f, m_playerStamina, 100.0f, sf::Color(250, 204, 21), "STA " + std::to_string(static_cast<int>(m_playerStamina)));

    // Bottom-right Weapon & Ammo panel
    if (const auto* w = m_inventory.activeWeapon()) {
        sf::RectangleShape wp({280.0f, 76.0f});
        wp.setPosition({sz.x - 298.0f, sz.y - 94.0f});
        wp.setFillColor(sf::Color(10, 14, 26, 220));
        wp.setOutlineThickness(1.5f);
        wp.setOutlineColor(sf::Color(250, 204, 21, 170));
        m_window.draw(wp);

        sf::Text wn(m_font, w->def.name, 16);
        wn.setFillColor(sf::Color(250, 204, 21));
        wn.setPosition({sz.x - 284.0f, sz.y - 84.0f});
        m_window.draw(wn);

        std::string ammoStr = w->reloading
            ? "RELOADING..."
            : (std::to_string(w->ammoInMag) + " / " + std::to_string(w->reserveAmmo) + "   [H] Med: " + std::to_string(m_inventory.medkits()));
        sf::Text wa(m_font, ammoStr, 14);
        wa.setFillColor(sf::Color::White);
        wa.setPosition({sz.x - 284.0f, sz.y - 56.0f});
        m_window.draw(wa);
    }

    // Top-left Operatives / Zone Timer
    int alive = 0;
    for (const auto& e : m_enemies) if (e.alive) ++alive;

    std::ostringstream topInfo;
    if (m_mode == GameMode::BlackoutSurvival) {
        topInfo << "ALIVE: " << (alive + (m_playerAlive ? 1 : 0))
                << "  |  KILLS: " << m_stats.kills
                << "  |  ZONE P" << std::min(5, m_zone.phase())
                << (m_zone.isShrinking() ? " SHRINK " : " WAIT ")
                << fmtTime(m_zone.timer());
    } else {
        topInfo << "WAVE: " << m_wave << "  |  ENEMIES: " << alive << "  |  KILLS: " << m_stats.kills;
    }
    if (m_playerCrouching) topInfo << "  |  [STEALTH]";

    sf::RectangleShape topBg({540.0f, 36.0f});
    topBg.setPosition({18.0f, 16.0f});
    topBg.setFillColor(sf::Color(10, 14, 26, 220));
    topBg.setOutlineThickness(1.0f);
    topBg.setOutlineColor(sf::Color(168, 85, 247, 170));
    m_window.draw(topBg);

    sf::Text topTxt(m_font, topInfo.str(), 14);
    topTxt.setFillColor(sf::Color::White);
    topTxt.setPosition({30.0f, 25.0f});
    m_window.draw(topTxt);

    if (m_debugMode) {
        sf::Text dbg(m_font, "DEBUG [F3]  FPS: " + std::to_string(static_cast<int>(m_fps)) +
            "  POS: " + std::to_string(static_cast<int>(m_playerPos.x)) + "," + std::to_string(static_cast<int>(m_playerPos.y)) +
            "  PROJ: " + std::to_string(m_bullets.size()), 12);
        dbg.setFillColor(sf::Color(250, 204, 21));
        dbg.setPosition({18.0f, 58.0f});
        m_window.draw(dbg);
    }
}

void Game::renderMinimap() {
    const sf::Vector2f sz = m_uiView.getSize();
    const float mmSize = 150.0f;
    const float mmX = sz.x - mmSize - 18.0f;
    const float mmY = 16.0f;
    const float scale = mmSize / World::WORLD_W;

    sf::RectangleShape bg({mmSize, mmSize});
    bg.setPosition({mmX, mmY});
    bg.setFillColor(sf::Color(8, 12, 22, 225));
    bg.setOutlineThickness(1.5f);
    bg.setOutlineColor(sf::Color(0, 210, 255, 180));
    m_window.draw(bg);

    if (m_mode == GameMode::BlackoutSurvival) {
        sf::CircleShape z(m_zone.radius() * scale, 32);
        z.setOrigin({z.getRadius(), z.getRadius()});
        z.setPosition({mmX + m_zone.center().x * scale, mmY + m_zone.center().y * scale});
        z.setFillColor(sf::Color::Transparent);
        z.setOutlineThickness(1.5f);
        z.setOutlineColor(sf::Color(255, 60, 100));
        m_window.draw(z);
    }

    // Extraction dot
    sf::CircleShape ex(3.5f);
    ex.setOrigin({3.5f, 3.5f});
    ex.setPosition({mmX + m_world.extractionCenter().x * scale, mmY + m_world.extractionCenter().y * scale});
    ex.setFillColor(sf::Color(60, 255, 160));
    m_window.draw(ex);

    // Player dot
    sf::CircleShape pd(4.0f);
    pd.setOrigin({4.0f, 4.0f});
    pd.setPosition({mmX + m_playerPos.x * scale, mmY + m_playerPos.y * scale});
    pd.setFillColor(sf::Color(0, 220, 255));
    m_window.draw(pd);
}

void Game::renderMainMenu() {
    if (!m_hasFont) return;
    const sf::Vector2f sz = m_uiView.getSize();

    // Animated cyberpunk grid background
    for (int x = 0; x < static_cast<int>(sz.x); x += 64) {
        sf::RectangleShape v({1.0f, sz.y});
        v.setPosition({static_cast<float>(x), 0.0f});
        v.setFillColor(sf::Color(0, 180, 255, 22));
        m_window.draw(v);
    }
    for (int y = 0; y < static_cast<int>(sz.y); y += 64) {
        sf::RectangleShape h({sz.x, 1.0f});
        h.setPosition({0.0f, static_cast<float>(y)});
        h.setFillColor(sf::Color(168, 85, 247, 22));
        m_window.draw(h);
    }

    if (m_hasLogo) {
        sf::Sprite logo(m_logoTexture);
        const auto lsz = m_logoTexture.getSize();
        const float targetSize = 112.0f;
        const float s = targetSize / static_cast<float>(lsz.x);
        logo.setScale({s, s});
        logo.setPosition({sz.x * 0.5f - targetSize * 0.5f, 36.0f});
        m_window.draw(logo);
    }

    sf::Text title(m_font, "SHADOW PROTOCOL: LAST SIGNAL", 42);
    title.setFillColor(sf::Color(0, 225, 255));
    title.setPosition({sz.x * 0.5f - 335.0f, 162.0f});
    m_window.draw(title);

    sf::Text tag(m_font, "One city. Twelve operatives. Only one survives.", 19);
    tag.setFillColor(sf::Color(215, 225, 240));
    tag.setPosition({sz.x * 0.5f - 238.0f, 220.0f});
    m_window.draw(tag);

    sf::Text opts(m_font,
        "[1] / [ENTER]   BLACKOUT SURVIVAL  (11 AI Operatives + Shrinking Zone)\n\n"
        "[2]             ENDLESS SURVIVAL   (Increasing Waves)\n\n"
        "[ESC]           EXIT\n\n"
        "Controls: WASD Move | Mouse Aim/Shoot | Shift Sprint | C Stealth\n"
        "          R Reload | Q/1-3 Switch Weapon | H/E Medkit | F3 Debug", 17);
    opts.setFillColor(sf::Color(245, 248, 255));
    opts.setPosition({sz.x * 0.5f - 330.0f, 290.0f});
    m_window.draw(opts);

    // SQLite Top-5 Leaderboard Panel
    sf::RectangleShape lbBox({660.0f, 155.0f});
    lbBox.setPosition({sz.x * 0.5f - 330.0f, 475.0f});
    lbBox.setFillColor(sf::Color(12, 18, 34, 230));
    lbBox.setOutlineThickness(1.5f);
    lbBox.setOutlineColor(sf::Color(250, 204, 21, 160));
    m_window.draw(lbBox);

    std::ostringstream lbText;
    lbText << "TOP 5 LEADERBOARD (SQLite)\n";
    if (m_topScores.empty()) {
        lbText << "No matches recorded yet — play a match to claim #1!";
    } else {
        for (size_t i = 0; i < m_topScores.size(); ++i) {
            const auto& r = m_topScores[i];
            lbText << "#" << (i + 1) << "  " << std::setw(8) << std::left << r.mode
                   << "  Kills: " << r.kills
                   << "  Rank: #" << r.placement
                   << "  Time: " << fmtTime(r.survivalTime)
                   << "  Acc: " << r.accuracy << "%\n";
        }
    }
    sf::Text lbTxt(m_font, lbText.str(), 14);
    lbTxt.setFillColor(sf::Color(254, 240, 138));
    lbTxt.setPosition({sz.x * 0.5f - 310.0f, 490.0f});
    m_window.draw(lbTxt);
}

void Game::renderPauseOverlay() {
    if (!m_hasFont) return;
    const sf::Vector2f sz = m_uiView.getSize();
    sf::RectangleShape dim(sz);
    dim.setFillColor(sf::Color(5, 8, 16, 180));
    m_window.draw(dim);

    sf::Text txt(m_font, "PAUSED\n\n[ENTER / ESC] Resume\n[R] Restart Match\n[M] Main Menu", 26);
    txt.setFillColor(sf::Color::White);
    txt.setPosition({sz.x * 0.5f - 160.0f, sz.y * 0.5f - 100.0f});
    m_window.draw(txt);
}

void Game::renderResultsOverlay() {
    if (!m_hasFont) return;
    const sf::Vector2f sz = m_uiView.getSize();
    sf::RectangleShape dim(sz);
    dim.setFillColor(sf::Color(5, 8, 16, 200));
    m_window.draw(dim);

    const std::string header = m_stats.victory ? "VICTORY — LAST SIGNAL SECURED" : "ELIMINATED";
    sf::Text h(m_font, header, 36);
    h.setFillColor(m_stats.victory ? sf::Color(60, 255, 160) : sf::Color(255, 70, 100));
    h.setPosition({sz.x * 0.5f - 280.0f, 160.0f});
    m_window.draw(h);

    const int acc = (m_stats.shotsFired > 0) ? (m_stats.shotsHit * 100 / m_stats.shotsFired) : 0;
    std::ostringstream oss;
    oss << "Placement:     #" << m_stats.placement << " / " << m_stats.totalOperatives << "\n"
        << "Survival Time: " << fmtTime(m_stats.survivalTime) << "\n"
        << "Kills:         " << m_stats.kills << "\n"
        << "Damage Dealt:  " << static_cast<int>(m_stats.damageDealt) << "\n"
        << "Items Looted:  " << m_stats.itemsCollected << "\n"
        << "Accuracy:      " << acc << "%\n"
        << "Best Wave:     " << m_saveData.bestWave << "\n\n"
        << "[ENTER / R] Play Again     [M] Main Menu";
    sf::Text body(m_font, oss.str(), 20);
    body.setFillColor(sf::Color::White);
    body.setPosition({sz.x * 0.5f - 220.0f, 250.0f});
    m_window.draw(body);
}

} // namespace sp

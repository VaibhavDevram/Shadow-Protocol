#pragma once

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "ai/AIController.hpp"
#include "combat/BlackoutZone.hpp"
#include "core/Types.hpp"
#include "inventory/Inventory.hpp"
#include "systems/Leaderboard.hpp"
#include "systems/SaveSystem.hpp"
#include "world/World.hpp"

namespace sp {

class Game {
public:
    Game();
    void run();

private:
    void startNewMatch(GameMode mode);
    void spawnEnemies(int count);
    void processEvents();
    void update(float dt);
    void updatePlayer(float dt);
    void updateWeapons(float dt);
    void updateBullets(float dt);
    void updateParticles(float dt);
    void updateSoundEvents(float dt);
    void checkLootPickup();
    void fireWeapon(int ownerId, WeaponInstance& weapon, Vec2 origin, Vec2 dir);
    void spawnParticles(Vec2 pos, int count, uint8_t r, uint8_t g, uint8_t b, float speed = 180.0f);
    void finishMatch(bool victory);

    void render();
    void renderWorld();
    void renderVisionCones();
    void renderLoot();
    void renderEntities();
    void renderBlackoutZone();
    void renderDebugOverlay();
    void renderHUD();
    void renderMinimap();
    void renderMainMenu();
    void renderPauseOverlay();
    void renderResultsOverlay();

    sf::RenderWindow m_window;
    sf::View m_worldView;
    sf::View m_uiView;
    sf::Font m_font;
    bool m_hasFont = false;
    sf::Texture m_logoTexture;
    bool m_hasLogo = false;

    // Synthesized procedural SFX (no external wav files required)
    sf::SoundBuffer m_shotBuffer;
    sf::SoundBuffer m_hitBuffer;
    sf::SoundBuffer m_lootBuffer;
    sf::SoundBuffer m_reloadBuffer;
    sf::SoundBuffer m_ambientBuffer;
    std::optional<sf::Sound> m_shotSound;
    std::optional<sf::Sound> m_hitSound;
    std::optional<sf::Sound> m_lootSound;
    std::optional<sf::Sound> m_reloadSound;
    std::optional<sf::Sound> m_ambientSound;
    void initAudio();

    GameState m_state = GameState::MainMenu;
    GameMode m_mode = GameMode::BlackoutSurvival;
    World m_world;
    BlackoutZone m_zone;
    Inventory m_inventory;
    Leaderboard m_leaderboard;
    std::vector<LeaderboardEntry> m_topScores;
    SaveData m_saveData;
    MatchStats m_stats;

    // Player
    Vec2 m_playerPos{1500.0f, 1500.0f};
    float m_playerAngle = 0.0f;
    float m_playerRadius = 16.0f;
    float m_playerHealth = 100.0f;
    float m_playerArmour = 30.0f;
    float m_playerStamina = 100.0f;
    bool m_playerCrouching = false;
    bool m_playerAlive = true;
    float m_playerHitFlash = 0.0f;
    float m_screenShake = 0.0f;
    float m_muzzleFlashTimer = 0.0f;
    Vec2 m_muzzlePos;

    // Entities & Systems
    std::vector<Enemy> m_enemies;
    std::vector<Bullet> m_bullets;
    std::vector<Particle> m_particles;
    std::vector<SoundEvent> m_soundEvents;

    std::vector<WeaponDef> m_weaponDefs;
    unsigned int m_matchSeed = 1001;
    int m_wave = 1;
    float m_waveBannerTimer = 0.0f;
    float m_fps = 60.0f;
    float m_menuTime = 0.0f;
    bool m_debugMode = false;
};

} // namespace sp

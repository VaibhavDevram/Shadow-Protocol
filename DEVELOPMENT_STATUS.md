# Development Status — Shadow Protocol: Last Signal

## Completed
- [x] C++20 + CMake + SFML 3 project structure
- [x] Delta-time game loop with smooth camera follow & screen shake
- [x] Hand-crafted NOVA-7 tile map (60×60 grid, 3000×3000 world units, 5 regions)
- [x] Circle-vs-tile collision resolution & line-of-sight raycasting
- [x] 5 weapons (Pistol, AR, SMG, Shotgun, Sniper), ammo, reloading, muzzle flashes
- [x] Randomised loot spawning & capacity-limited inventory (`Inventory`)
- [x] AI Finite State Machine (`AIController`) with 3 personalities
- [x] 8-directional A* pathfinding (`Pathfinder`) with octile heuristic & periodic repathing
- [x] Vision cones, crouch stealth, and gunfire/sprint sound events
- [x] 5-phase shrinking Blackout Zone (`BlackoutZone`)
- [x] Main Menu, HUD, Minimap, Pause, Results screen, Endless Survival mode
- [x] Synthesized procedural SFX (`sf::SoundBuffer`)
- [x] F3 Debug Overlay (FPS, coordinates, A* paths, AI state labels)
- [x] JSON save system (`SaveSystem` with `nlohmann/json`)
- [x] Automated unit tests (`tests/test_core.cpp`)

## Next Milestones
- [ ] Run CMake configure, build, execute `shadow_protocol_tests`, and launch `ShadowProtocol.exe`
- [ ] Capture gameplay screenshots/GIF for GitHub README

<p align="center">
  <img src="assets/ui/logo.png" alt="Shadow Protocol: Last Signal Logo" width="180" />
</p>

# SHADOW PROTOCOL: LAST SIGNAL



![Shadow Protocol Gameplay](https://raw.githubusercontent.com/VaibhavDevram/VaibhavDevram.github.io/main/assets/shadow-protocol.png)

*"One city. Twelve operatives. Only one survives."*

**Play Now (Windows Download):** [Download v1.0.0 (`ShadowProtocol-Windows.zip`)](https://github.com/VaibhavDevram/Shadow-Protocol/releases/tag/v1.0.0) — extract and double-click `ShadowProtocol.exe`!

A single-player, top-down cyberpunk tactical survival shooter built in **C++20**, **SFML 3**, and **CMake** — featuring **A\* pathfinding**, **Finite State Machines (FSM)**, **raycasted stealth vision cones**, **5 weapons**, **randomised looting**, a **5-phase shrinking Blackout Zone**, and **Endless Survival** wave mode.

## Features
- **NOVA-7 City Map (3000 × 3000)**: 5 distinct hand-crafted regions — *Neon District*, *Industrial Zone*, *Residential Area*, *Research Facility*, and *Extraction Hub*.
- **5 Weapons**: Pulse Pistol, Viper AR-47, Neon-X SMG, Breacher SG-8 Shotgun (multi-pellet), and Spectre SR-9 Sniper Rifle.
- **Tactical Stealth**: Vision cones, line-of-sight wall raycasting, crouching (`C`) to reduce detection/noise, and gunfire sound events that draw enemies to investigate.
- **Intelligent AI (11 Rival Operatives)**: FSM (`IDLE`, `LOOTING`, `PATROL`, `INVESTIGATE`, `CHASE`, `ATTACK`, `RETREAT`, `DEAD`) with 3 personalities (*Aggressive*, *Defensive*, *Scavenger*).
- **A\* Grid Pathfinding**: 8-directional A\* with octile heuristic, corner-cut prevention, and periodic path caching.
- **Blackout Zone**: 5-phase shrinking containment ring with countdown, next-zone preview, and exposure damage.
- **Procedural Audio & Effects**: Synthesized gunshot/hit/loot SFX via `sf::SoundBuffer`, muzzle flashes, sparks, screen shake, minimap, and **F3 Debug Overlay**.
- **Automated Unit Tests**: `shadow_protocol_tests` covering A\*, Inventory, Combat/Armour, Blackout Zone, and AI state transitions.

## Controls
| Key | Action |
|---|---|
| `WASD` | Move |
| `Mouse` | Aim |
| `Left Click` | Shoot |
| `Shift` | Sprint (uses stamina, creates noise) |
| `C` | Toggle Stealth Crouch |
| `R` | Reload |
| `Q` / `1–3` | Switch Weapon |
| `H` / `E` | Use Medkit |
| `F3` | Toggle Debug Overlay (FPS, A\* paths, AI states) |
| `Esc` | Pause / Resume |

## Build & Run (MSYS2 UCRT64)
```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/ShadowProtocol.exe
```

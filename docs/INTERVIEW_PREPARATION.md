# Interview Preparation — Shadow Protocol: Last Signal

## 1. Why C++ and SFML 3?
- **C++20** gives deterministic memory control, strong typing, STL containers (`std::vector`, `std::priority_queue`), and high frame-rate performance for real-time simulations.
- **SFML 3** provides lightweight windowing, 2D rendering, input, and audio without hiding core algorithms behind a heavy game engine.

## 2. What is a Game Loop & Delta Time?
- Every frame runs: **Input → Update → Render**.
- `dt` (`clock.restart().asSeconds()`, clamped to `0.05s`) ensures movement, timers, and zone shrinking run at the exact same speed regardless of FPS.

## 3. How does your A* Pathfinding work? (`src/pathfinding/Pathfinder.cpp`)
- Represents the 3000×3000 NOVA-7 map as a `60×60` grid (`50×50` world units per tile).
- Maintains `gScore` (cost from start), `parent` array (for reconstructing the path), `closed` array, and a min-heap `std::priority_queue` ordered by `f = g + h`.
- Uses the **octile heuristic** for 8-directional movement and blocks corner-cutting across diagonal walls.
- **Optimization**: Enemies cache their path and only recalculate every `0.55s–1.15s` (never every frame).

## 4. Why Finite State Machines (FSM) for Enemy AI? (`src/ai/AIController.cpp`)
- Keeps AI behaviour modular and predictable using explicit states: `IDLE`, `LOOTING`, `PATROL`, `INVESTIGATE`, `CHASE`, `ATTACK`, `RETREAT`, `DEAD`.
- State transitions are driven by vision-cone raycasting, sound events (gunfire/sprinting), health thresholds, and safe-zone exposure.

## 5. How does Stealth / Vision Detection work?
- An enemy sees the player only if: (1) within detection range (reduced while crouching), (2) inside its field-of-view angle (`~75°`), and (3) `World::hasLineOfSight()` raycast hits no blocking wall/building/cover tile.

## 6. How does Collision & Damage work?
- **Movement collision**: Circle-vs-AABB against the 3×3 neighborhood of solid tiles around an entity, pushing the entity out along the shortest penetration vector.
- **Armour formula**: `applyDamageWithArmour()` absorbs 60% of incoming damage from the armour pool until depleted, preventing negative HP.

#pragma once

#include <functional>
#include <vector>
#include "core/Types.hpp"

namespace sp {

class Pathfinder {
public:
    using WalkableFn = std::function<bool(int, int)>;

    // Computes shortest 8-directional path using A* with octile heuristic.
    // Returns an empty vector if start/goal are invalid or unreachable.
    static std::vector<GridPos> findPath(
        int width,
        int height,
        GridPos start,
        GridPos goal,
        const WalkableFn& isWalkable
    );
};

} // namespace sp

#include "pathfinding/Pathfinder.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <vector>

namespace sp {

namespace {

struct NodeRecord {
    int x = 0;
    int y = 0;
    float f = 0.0f;
    bool operator>(const NodeRecord& other) const { return f > other.f; }
};

float octileHeuristic(int x1, int y1, int x2, int y2) {
    const float dx = static_cast<float>(std::abs(x1 - x2));
    const float dy = static_cast<float>(std::abs(y1 - y2));
    const float dMin = std::min(dx, dy);
    const float dMax = std::max(dx, dy);
    return dMax + (1.41421356f - 1.0f) * dMin;
}

} // namespace

std::vector<GridPos> Pathfinder::findPath(
    int width,
    int height,
    GridPos start,
    GridPos goal,
    const WalkableFn& isWalkable
) {
    auto inBounds = [&](int x, int y) {
        return x >= 0 && y >= 0 && x < width && y < height;
    };

    if (!inBounds(start.x, start.y) || !inBounds(goal.x, goal.y)) {
        return {};
    }
    if (!isWalkable(goal.x, goal.y)) {
        return {};
    }
    if (start == goal) {
        return {start};
    }

    const int total = width * height;
    auto idx = [width](int x, int y) { return y * width + x; };

    std::vector<float> gScore(total, std::numeric_limits<float>::infinity());
    std::vector<int> parent(total, -1);
    std::vector<bool> closed(total, false);

    std::priority_queue<NodeRecord, std::vector<NodeRecord>, std::greater<NodeRecord>> open;

    const int startIdx = idx(start.x, start.y);
    const int goalIdx = idx(goal.x, goal.y);
    gScore[startIdx] = 0.0f;
    open.push({start.x, start.y, octileHeuristic(start.x, start.y, goal.x, goal.y)});

    // 8 directions (cardinal + diagonal)
    constexpr int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    constexpr int dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    constexpr float cost[8] = {1.0f, 1.0f, 1.0f, 1.0f, 1.41421356f, 1.41421356f, 1.41421356f, 1.41421356f};

    bool found = false;
    while (!open.empty()) {
        const NodeRecord current = open.top();
        open.pop();

        const int cIdx = idx(current.x, current.y);
        if (closed[cIdx]) continue;
        closed[cIdx] = true;

        if (cIdx == goalIdx) {
            found = true;
            break;
        }

        for (int i = 0; i < 8; ++i) {
            const int nx = current.x + dx[i];
            const int ny = current.y + dy[i];
            if (!inBounds(nx, ny) || !isWalkable(nx, ny)) continue;

            // Prevent corner cutting across blocked diagonal neighbors
            if (i >= 4) {
                if (!isWalkable(current.x + dx[i], current.y) ||
                    !isWalkable(current.x, current.y + dy[i])) {
                    continue;
                }
            }

            const int nIdx = idx(nx, ny);
            if (closed[nIdx]) continue;

            const float tentativeG = gScore[cIdx] + cost[i];
            if (tentativeG < gScore[nIdx]) {
                gScore[nIdx] = tentativeG;
                parent[nIdx] = cIdx;
                const float f = tentativeG + octileHeuristic(nx, ny, goal.x, goal.y);
                open.push({nx, ny, f});
            }
        }
    }

    if (!found) return {};

    std::vector<GridPos> path;
    for (int curr = goalIdx; curr != -1; curr = parent[curr]) {
        path.push_back({curr % width, curr / width});
    }
    std::reverse(path.begin(), path.end());
    return path;
}

} // namespace sp

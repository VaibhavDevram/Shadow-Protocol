#pragma once

#include <string>
#include <vector>

namespace sp {

struct LeaderboardEntry {
    int id = 0;
    std::string mode;
    int placement = 12;
    int kills = 0;
    int waveReached = 1;
    float survivalTime = 0.0f;
    int accuracy = 0;
    std::string playedAt;
};

class Leaderboard {
public:
    explicit Leaderboard(std::string dbPath = "shadow_protocol.db");

    bool init();
    bool recordMatch(const std::string& mode, int placement, int kills, int waveReached, float survivalTime, int accuracy);
    std::vector<LeaderboardEntry> getTopEntries(int limit = 5) const;

private:
    std::string m_dbPath;
};

} // namespace sp

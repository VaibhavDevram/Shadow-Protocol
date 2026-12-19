#pragma once

#include <string>

namespace sp {

struct SaveData {
    int version = 1;
    int bestWave = 1;
    int totalWins = 0;
    int totalMatches = 0;
    int totalKills = 0;
    float masterVolume = 0.7f;
};

class SaveSystem {
public:
    static SaveData load(const std::string& path = "save_data.json");
    static bool save(const SaveData& data, const std::string& path = "save_data.json");
};

} // namespace sp

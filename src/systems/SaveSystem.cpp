#include "systems/SaveSystem.hpp"

#include <fstream>
#ifdef HAS_NLOHMANN_JSON
#include <nlohmann/json.hpp>
#endif

namespace sp {

SaveData SaveSystem::load(const std::string& path) {
    SaveData data;
    std::ifstream in(path);
    if (!in.is_open()) return data;

#ifdef HAS_NLOHMANN_JSON
    try {
        nlohmann::json j;
        in >> j;
        data.version = j.value("version", 1);
        data.bestWave = j.value("bestWave", 1);
        data.totalWins = j.value("totalWins", 0);
        data.totalMatches = j.value("totalMatches", 0);
        data.totalKills = j.value("totalKills", 0);
        data.masterVolume = j.value("masterVolume", 0.7f);
    } catch (...) {
        return SaveData{};
    }
#endif
    return data;
}

bool SaveSystem::save(const SaveData& data, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

#ifdef HAS_NLOHMANN_JSON
    nlohmann::json j;
    j["version"] = data.version;
    j["bestWave"] = data.bestWave;
    j["totalWins"] = data.totalWins;
    j["totalMatches"] = data.totalMatches;
    j["totalKills"] = data.totalKills;
    j["masterVolume"] = data.masterVolume;
    out << j.dump(2);
#else
    out << "{\n"
        << "  \"version\": " << data.version << ",\n"
        << "  \"bestWave\": " << data.bestWave << ",\n"
        << "  \"totalWins\": " << data.totalWins << ",\n"
        << "  \"totalMatches\": " << data.totalMatches << ",\n"
        << "  \"totalKills\": " << data.totalKills << ",\n"
        << "  \"masterVolume\": " << data.masterVolume << "\n"
        << "}\n";
#endif
    return true;
}

} // namespace sp

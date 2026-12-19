#include "systems/Leaderboard.hpp"

#include <sqlite3.h>
#include <ctime>
#include <sstream>

namespace sp {

namespace {

std::string currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&now);
    char buf[32] = {};
    if (tmPtr) {
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", tmPtr);
    }
    return std::string(buf);
}

} // namespace

Leaderboard::Leaderboard(std::string dbPath) : m_dbPath(std::move(dbPath)) {}

bool Leaderboard::init() {
    sqlite3* db = nullptr;
    if (sqlite3_open(m_dbPath.c_str(), &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return false;
    }

    const char* sql =
        "CREATE TABLE IF NOT EXISTS leaderboard ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  mode TEXT NOT NULL,"
        "  placement INTEGER NOT NULL,"
        "  kills INTEGER NOT NULL,"
        "  wave_reached INTEGER NOT NULL,"
        "  survival_time REAL NOT NULL,"
        "  accuracy INTEGER NOT NULL,"
        "  played_at TEXT NOT NULL"
        ");";

    char* errMsg = nullptr;
    const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (errMsg) sqlite3_free(errMsg);
    sqlite3_close(db);
    return rc == SQLITE_OK;
}

bool Leaderboard::recordMatch(
    const std::string& mode,
    int placement,
    int kills,
    int waveReached,
    float survivalTime,
    int accuracy
) {
    sqlite3* db = nullptr;
    if (sqlite3_open(m_dbPath.c_str(), &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return false;
    }

    const char* sql =
        "INSERT INTO leaderboard (mode, placement, kills, wave_reached, survival_time, accuracy, played_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    bool ok = false;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        const std::string ts = currentTimestamp();
        sqlite3_bind_text(stmt, 1, mode.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, placement);
        sqlite3_bind_int(stmt, 3, kills);
        sqlite3_bind_int(stmt, 4, waveReached);
        sqlite3_bind_double(stmt, 5, static_cast<double>(survivalTime));
        sqlite3_bind_int(stmt, 6, accuracy);
        sqlite3_bind_text(stmt, 7, ts.c_str(), -1, SQLITE_TRANSIENT);
        ok = (sqlite3_step(stmt) == SQLITE_DONE);
    }
    if (stmt) sqlite3_finalize(stmt);
    sqlite3_close(db);
    return ok;
}

std::vector<LeaderboardEntry> Leaderboard::getTopEntries(int limit) const {
    std::vector<LeaderboardEntry> rows;
    sqlite3* db = nullptr;
    if (sqlite3_open(m_dbPath.c_str(), &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return rows;
    }

    const char* sql =
        "SELECT id, mode, placement, kills, wave_reached, survival_time, accuracy, played_at "
        "FROM leaderboard "
        "ORDER BY kills DESC, placement ASC, survival_time DESC "
        "LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, limit);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            LeaderboardEntry e;
            e.id = sqlite3_column_int(stmt, 0);
            const unsigned char* m = sqlite3_column_text(stmt, 1);
            e.mode = m ? reinterpret_cast<const char*>(m) : "";
            e.placement = sqlite3_column_int(stmt, 2);
            e.kills = sqlite3_column_int(stmt, 3);
            e.waveReached = sqlite3_column_int(stmt, 4);
            e.survivalTime = static_cast<float>(sqlite3_column_double(stmt, 5));
            e.accuracy = sqlite3_column_int(stmt, 6);
            const unsigned char* ts = sqlite3_column_text(stmt, 7);
            e.playedAt = ts ? reinterpret_cast<const char*>(ts) : "";
            rows.push_back(std::move(e));
        }
    }
    if (stmt) sqlite3_finalize(stmt);
    sqlite3_close(db);
    return rows;
}

} // namespace sp

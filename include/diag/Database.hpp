#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "diag/Event.hpp"

struct sqlite3;

namespace diag {

// Thin RAII wrapper around an SQLite connection.
// All queries are parameterized (no string concatenation of user input).
class Database {
public:
    struct Row {
        std::string timestamp, ecu, type, code, severity, extra;
        std::optional<double> value;
    };
    struct SensorStats {
        long long count = 0;
        double min = 0, max = 0, avg = 0;
    };

    explicit Database(const std::string& path);  // use ":memory:" for tests
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Inserts all events inside a single transaction (all-or-nothing).
    void insertAll(const std::vector<std::unique_ptr<Event>>& events);

    long long totalEvents() const;
    std::vector<std::pair<std::string, long long>> countByEcu() const;
    std::vector<std::pair<std::string, long long>> topDtcs(int limit) const;
    std::optional<SensorStats> sensorStats(const std::string& code) const;
    std::vector<Row> findDtcs(const std::optional<std::string>& severity,
                              const std::optional<std::string>& ecu) const;
    // Sensor readings below `min` or above `max` (either bound may be omitted).
    std::vector<Row> outOfRange(const std::string& code, std::optional<double> min,
                                std::optional<double> max) const;

private:
    void exec(const std::string& sql);
    sqlite3* db_ = nullptr;
};

}  // namespace diag

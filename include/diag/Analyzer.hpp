#pragma once
#include <optional>
#include <string>
#include <vector>

#include "diag/Database.hpp"

namespace diag {

// Acceptable operating range for a sensor. Missing bound = unbounded.
struct Threshold {
    std::string code;
    std::optional<double> min;
    std::optional<double> max;
};

struct Anomaly {
    Database::Row reading;
    std::string reason;
};

class Analyzer {
public:
    Analyzer(const Database& db, std::vector<Threshold> thresholds);

    static std::vector<Threshold> defaultThresholds();

    std::vector<Anomaly> findAnomalies() const;
    // Multi-line text report: totals, events per ECU, top DTCs, sensor stats, anomalies.
    std::string report() const;

private:
    const Database& db_;
    std::vector<Threshold> thresholds_;
};

}  // namespace diag

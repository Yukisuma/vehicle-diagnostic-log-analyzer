#include "diag/Analyzer.hpp"

#include <iomanip>
#include <sstream>

namespace diag {

Analyzer::Analyzer(const Database& db, std::vector<Threshold> thresholds)
    : db_(db), thresholds_(std::move(thresholds)) {}

std::vector<Threshold> Analyzer::defaultThresholds() {
    return {
        {"ENGINE_RPM", std::nullopt, 6500.0},
        {"COOLANT_TEMP", std::nullopt, 110.0},
        {"BATTERY_VOLTAGE", 11.5, 14.8},
        {"VEHICLE_SPEED", std::nullopt, 180.0},
    };
}

std::vector<Anomaly> Analyzer::findAnomalies() const {
    std::vector<Anomaly> out;
    for (const auto& t : thresholds_) {
        for (auto& row : db_.outOfRange(t.code, t.min, t.max)) {
            std::ostringstream why;
            why << t.code << " out of range";
            if (t.min) why << " (min " << *t.min << ")";
            if (t.max) why << " (max " << *t.max << ")";
            out.push_back({std::move(row), why.str()});
        }
    }
    return out;
}

std::string Analyzer::report() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2);
    os << "=== Vehicle Diagnostic Report ===\n";
    os << "Total events: " << db_.totalEvents() << "\n\n";

    os << "Events per ECU:\n";
    for (const auto& [ecu, n] : db_.countByEcu()) os << "  " << std::left << std::setw(14) << ecu << n << "\n";

    os << "\nTop trouble codes:\n";
    for (const auto& [code, n] : db_.topDtcs(5)) os << "  " << std::left << std::setw(14) << code << n << "x\n";

    os << "\nSensor statistics:\n";
    for (const auto& t : thresholds_) {
        if (auto st = db_.sensorStats(t.code)) {
            os << "  " << std::left << std::setw(16) << t.code << "n=" << st->count << "  min=" << st->min
               << "  max=" << st->max << "  avg=" << st->avg << "\n";
        }
    }

    const auto anomalies = findAnomalies();
    os << "\nThreshold violations: " << anomalies.size() << "\n";
    std::size_t shown = 0;
    for (const auto& a : anomalies) {
        if (shown++ == 10) { os << "  ... and " << anomalies.size() - 10 << " more\n"; break; }
        os << "  " << a.reading.timestamp << "  " << a.reading.ecu << "  " << a.reading.code << " = "
           << *a.reading.value << " " << a.reading.extra << "\n";
    }
    return os.str();
}

}  // namespace diag

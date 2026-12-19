#include <fstream>
#include <iostream>
#include <optional>
#include <string>

#include "diag/Analyzer.hpp"
#include "diag/Database.hpp"
#include "diag/Parser.hpp"

namespace {

void usage() {
    std::cout <<
        "Vehicle Diagnostic Log Analyzer\n\n"
        "Usage:\n"
        "  diagtool import <log.csv> <db>                   Parse a log and store it in SQLite\n"
        "  diagtool report <db>                             Summary, statistics and anomalies\n"
        "  diagtool dtc <db> [--severity S] [--ecu NAME]    List trouble codes (S: INFO|WARNING|CRITICAL)\n"
        "  diagtool sensor <db> <CODE>                      Statistics for one sensor (e.g. ENGINE_RPM)\n";
}

std::optional<std::string> option(int argc, char** argv, const std::string& name) {
    for (int i = 0; i + 1 < argc; ++i)
        if (name == argv[i]) return std::string(argv[i + 1]);
    return std::nullopt;
}

int cmdImport(const std::string& logPath, const std::string& dbPath) {
    std::ifstream in(logPath);
    if (!in) { std::cerr << "error: cannot open " << logPath << "\n"; return 1; }
    auto result = diag::parseStream(in);
    diag::Database db(dbPath);
    db.insertAll(result.events);
    std::cout << "Imported " << result.events.size() << " events, skipped "
              << result.errors.size() << " malformed lines.\n";
    for (std::size_t i = 0; i < result.errors.size() && i < 5; ++i)
        std::cout << "  " << result.errors[i] << "\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    const std::string cmd = argv[1];
    try {
        if (cmd == "import" && argc >= 4) return cmdImport(argv[2], argv[3]);

        if (cmd == "report" && argc >= 3) {
            diag::Database db(argv[2]);
            std::cout << diag::Analyzer(db, diag::Analyzer::defaultThresholds()).report();
            return 0;
        }
        if (cmd == "dtc" && argc >= 3) {
            diag::Database db(argv[2]);
            const auto rows = db.findDtcs(option(argc, argv, "--severity"), option(argc, argv, "--ecu"));
            for (const auto& r : rows)
                std::cout << r.timestamp << "  " << r.ecu << "  " << r.code << "  [" << r.severity << "]  "
                          << r.extra << "\n";
            std::cout << rows.size() << " trouble code(s) found.\n";
            return 0;
        }
        if (cmd == "sensor" && argc >= 4) {
            diag::Database db(argv[2]);
            const auto st = db.sensorStats(argv[3]);
            if (!st) { std::cout << "No readings for " << argv[3] << "\n"; return 1; }
            std::cout << argv[3] << ": n=" << st->count << " min=" << st->min << " max=" << st->max
                      << " avg=" << st->avg << "\n";
            return 0;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 2;
    }
    usage();
    return 1;
}

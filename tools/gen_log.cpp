// Generates a deterministic synthetic ECU log for demos and testing.
// Usage: gen_log [num_lines] > data/sample_log.csv
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <random>

int main(int argc, char** argv) {
    const int n = argc > 1 ? std::atoi(argv[1]) : 1000;
    std::mt19937 rng(42);
    auto uni = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };

    struct Dtc { const char *ecu, *code, *sev, *desc; };
    const Dtc dtcs[] = {
        {"ENGINE", "P0300", "CRITICAL", "Random misfire detected"},
        {"ENGINE", "P0217", "CRITICAL", "Engine overtemperature condition"},
        {"ENGINE", "P0420", "WARNING", "Catalyst efficiency below threshold"},
        {"BRAKE", "C0035", "WARNING", "Front wheel speed sensor circuit fault"},
        {"BMS", "P0A80", "WARNING", "Replace hybrid battery pack"},
        {"TRANSMISSION", "U0100", "CRITICAL", "Lost communication with ECM"},
        {"BODY", "B1000", "INFO", "ECU internal self-check passed"},
    };

    std::puts("timestamp,ecu,type,code,value,extra");
    int sec = 0;
    for (int i = 0; i < n; ++i) {
        sec += 1 + static_cast<int>(rng() % 3);
        char ts[32];
        std::snprintf(ts, sizeof ts, "2026-01-05T%02d:%02d:%02d", 8 + sec / 3600, (sec / 60) % 60, sec % 60);

        if (i % 97 == 96) { std::printf("%s,ENGINE,SENSOR,ENGINE_RPM,not_a_number,rpm\n", ts); continue; }  // malformed
        const int pick = static_cast<int>(rng() % 100);
        if (pick < 6) {
            const Dtc& d = dtcs[rng() % (sizeof dtcs / sizeof dtcs[0])];
            std::printf("%s,%s,DTC,%s,%s,%s\n", ts, d.ecu, d.code, d.sev, d.desc);
        } else if (pick < 40) {
            std::printf("%s,ENGINE,SENSOR,ENGINE_RPM,%.0f,rpm\n", ts, uni(800, 6900));
        } else if (pick < 65) {
            std::printf("%s,ENGINE,SENSOR,COOLANT_TEMP,%.1f,degC\n", ts, uni(70, 115));
        } else if (pick < 85) {
            std::printf("%s,BMS,SENSOR,BATTERY_VOLTAGE,%.2f,V\n", ts, uni(11.2, 14.9));
        } else {
            std::printf("%s,TRANSMISSION,SENSOR,VEHICLE_SPEED,%.0f,km/h\n", ts, uni(0, 190));
        }
    }
    return 0;
}

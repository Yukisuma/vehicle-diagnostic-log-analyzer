#include <iostream>
#include <memory>
#include <sstream>

#include "diag/Analyzer.hpp"
#include "diag/Database.hpp"
#include "diag/Parser.hpp"

static int failures = 0;
#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__ << "  " #cond "\n";  \
            ++failures;                                                                \
        }                                                                              \
    } while (0)

static bool throwsParseError(const std::string& line) {
    try { diag::parseLine(line); } catch (const diag::ParseError&) { return true; }
    return false;
}

static void testParser() {
    auto dtc = diag::parseLine("2026-01-05T10:15:30,ENGINE,DTC,P0300,CRITICAL,Random misfire");
    CHECK(dtc->type() == "DTC");
    CHECK(dtc->severity() == diag::Severity::Critical);
    CHECK(!dtc->numericValue().has_value());

    auto s = diag::parseLine("2026-01-05T10:15:31,ENGINE,SENSOR,ENGINE_RPM,3200,rpm");
    CHECK(s->type() == "SENSOR");
    CHECK(s->numericValue().value() == 3200.0);
    CHECK(s->extra() == "rpm");

    CHECK(throwsParseError("garbage"));
    CHECK(throwsParseError("2026-01-05T10:15:31,ENGINE,SENSOR,ENGINE_RPM,abc,rpm"));
    CHECK(throwsParseError("2026-01-05 10:15:31,ENGINE,SENSOR,ENGINE_RPM,1,rpm"));
    CHECK(throwsParseError("2026-01-05T10:15:31,ENGINE,DTC,P0300,SEVERE,x"));
    CHECK(throwsParseError("2026-01-05T10:15:31,ENGINE,PING,P0300,1,x"));

    std::istringstream in(
        "timestamp,ecu,type,code,value,extra\n# comment\n\n"
        "2026-01-05T10:00:00,BMS,SENSOR,BATTERY_VOLTAGE,12.6,V\n"
        "bad line\n");
    auto r = diag::parseStream(in);
    CHECK(r.events.size() == 1);
    CHECK(r.errors.size() == 1);
    CHECK(r.errors[0].find("line 5") == 0);
}

static diag::ParseResult sample() {
    std::istringstream in(
        "2026-01-05T10:00:00,ENGINE,SENSOR,ENGINE_RPM,3000,rpm\n"
        "2026-01-05T10:00:01,ENGINE,SENSOR,ENGINE_RPM,7000,rpm\n"
        "2026-01-05T10:00:02,ENGINE,SENSOR,ENGINE_RPM,1000,rpm\n"
        "2026-01-05T10:00:03,BMS,SENSOR,BATTERY_VOLTAGE,11.0,V\n"
        "2026-01-05T10:00:04,ENGINE,DTC,P0300,CRITICAL,Misfire\n"
        "2026-01-05T10:00:05,ENGINE,DTC,P0300,CRITICAL,Misfire\n"
        "2026-01-05T10:00:06,BRAKE,DTC,C0035,WARNING,Wheel speed sensor\n");
    return diag::parseStream(in);
}

static void testDatabase() {
    auto data = sample();
    diag::Database db(":memory:");
    db.insertAll(data.events);
    CHECK(db.totalEvents() == 7);

    auto byEcu = db.countByEcu();
    CHECK(byEcu.front().first == "ENGINE" && byEcu.front().second == 5);

    auto top = db.topDtcs(1);
    CHECK(top.size() == 1 && top[0].first == "P0300" && top[0].second == 2);

    auto st = db.sensorStats("ENGINE_RPM");
    CHECK(st.has_value() && st->count == 3 && st->min == 1000 && st->max == 7000);
    CHECK(!db.sensorStats("NOPE").has_value());

    CHECK(db.findDtcs(std::nullopt, std::nullopt).size() == 3);
    CHECK(db.findDtcs(std::string("CRITICAL"), std::nullopt).size() == 2);
    CHECK(db.findDtcs(std::nullopt, std::string("BRAKE")).size() == 1);
    // SQL-injection style input is treated as plain data.
    CHECK(db.findDtcs(std::string("' OR 1=1 --"), std::nullopt).empty());
}

static void testAnalyzer() {
    auto data = sample();
    diag::Database db(":memory:");
    db.insertAll(data.events);
    diag::Analyzer a(db, diag::Analyzer::defaultThresholds());
    auto anomalies = a.findAnomalies();
    CHECK(anomalies.size() == 2);  // 7000 rpm and 11.0 V
    CHECK(a.report().find("Total events: 7") != std::string::npos);
}

int main() {
    testParser();
    testDatabase();
    testAnalyzer();
    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}

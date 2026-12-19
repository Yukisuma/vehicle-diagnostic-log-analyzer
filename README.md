# Vehicle Diagnostic Log Analyzer (C++17)

A command-line tool that parses ECU diagnostic logs (trouble codes and sensor readings), stores them in a
SQLite database and produces analysis reports, including detection of sensor values outside safe operating ranges.
Inspired by automotive diagnostic tooling (OBD-II style DTCs and sensor data).

[![CI](../../actions/workflows/ci.yml/badge.svg)](../../actions/workflows/ci.yml)

## Features
- **Object-oriented design:** abstract `Event` base class with `DtcEvent` and `SensorEvent` (polymorphism, `virtual` interface, `std::unique_ptr` ownership)
- **Robust CSV parser:** validates timestamps, severities and numbers; malformed lines are reported, not fatal
- **SQLite storage (SQL):** schema with indexes, transactional bulk insert (rollback on failure), aggregate queries (`GROUP BY`, `MIN/MAX/AVG`)
- **Safe queries:** all SQL uses prepared, parameterized statements (no SQL injection)
- **RAII everywhere:** database handle and prepared statements are wrapped in classes, with no manual cleanup
- **Unit tests** (CTest) and **GitHub Actions CI**; also verified clean under AddressSanitizer and UBSan

## Build
Requires a C++17 compiler, CMake 3.14+ and SQLite3 development files (`sudo apt install libsqlite3-dev cmake g++`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Usage
```bash
./build/gen_log 1000 > data/sample_log.csv          # optional: regenerate synthetic data
./build/diagtool import data/sample_log.csv diag.db
./build/diagtool report diag.db
./build/diagtool dtc diag.db --severity CRITICAL --ecu ENGINE
./build/diagtool sensor diag.db ENGINE_RPM
```

### Log format
```
timestamp,ecu,type,code,value,extra
2026-01-05T10:15:30,ENGINE,DTC,P0300,CRITICAL,Random misfire detected
2026-01-05T10:15:31,ENGINE,SENSOR,ENGINE_RPM,3200,rpm
```

### Example output
```
Imported 990 events, skipped 10 malformed lines.
  line 98: invalid number: not_a_number

=== Vehicle Diagnostic Report ===
Total events: 990

Events per ECU:
  ENGINE        612
  BMS           204
  TRANSMISSION  159

Top trouble codes:
  U0100         14x
  P0217         9x

Sensor statistics:
  ENGINE_RPM      n=357  min=805.00  max=6890.00  avg=3897.45
  BATTERY_VOLTAGE n=196  min=11.24  max=14.89  avg=13.09

Threshold violations: 77
```

## Project structure
```
include/diag/   public headers (Event, Parser, Database, Analyzer)
src/            implementation + CLI entry point (main.cpp)
tests/          unit tests (CTest)
tools/          synthetic log generator
data/           sample log
```

## Possible extensions
- Decode real CAN/OBD-II frames; export reports as JSON; REST API layer on top of the database.

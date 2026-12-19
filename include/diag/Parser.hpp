#pragma once
#include <istream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "diag/Event.hpp"

namespace diag {

class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Log format (CSV, one event per line):
//   timestamp,ecu,type,code,value,extra
//   2026-01-05T10:15:30,ENGINE,DTC,P0300,CRITICAL,Random misfire detected
//   2026-01-05T10:15:31,ENGINE,SENSOR,ENGINE_RPM,3200,rpm
// Throws ParseError on malformed input.
std::unique_ptr<Event> parseLine(const std::string& line);

struct ParseResult {
    std::vector<std::unique_ptr<Event>> events;
    std::vector<std::string> errors;  // "line N: reason"
};

// Blank lines, '#' comments and the header row are ignored.
// Malformed lines are collected in `errors` instead of aborting the import.
ParseResult parseStream(std::istream& in);

}  // namespace diag

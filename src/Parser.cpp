#include "diag/Parser.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>

namespace diag {
namespace {

std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> split(const std::string& line, char delim) {
    std::vector<std::string> out;
    std::string field;
    std::istringstream ss(line);
    while (std::getline(ss, field, delim)) out.push_back(trim(field));
    if (!line.empty() && line.back() == delim) out.emplace_back();
    return out;
}

// Expects YYYY-MM-DDTHH:MM:SS
bool validTimestamp(const std::string& t) {
    if (t.size() != 19) return false;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const char c = t[i];
        if (i == 4 || i == 7) { if (c != '-') return false; }
        else if (i == 10) { if (c != 'T') return false; }
        else if (i == 13 || i == 16) { if (c != ':') return false; }
        else if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

double parseNumber(const std::string& text) {
    if (text.empty()) throw ParseError("empty numeric value");
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0') throw ParseError("invalid number: " + text);
    return v;
}

}  // namespace

std::unique_ptr<Event> parseLine(const std::string& line) {
    const auto f = split(line, ',');
    if (f.size() != 6) throw ParseError("expected 6 fields, got " + std::to_string(f.size()));
    const std::string &ts = f[0], &ecu = f[1], &type = f[2], &code = f[3], &value = f[4], &extra = f[5];

    if (!validTimestamp(ts)) throw ParseError("invalid timestamp: " + ts);
    if (ecu.empty()) throw ParseError("missing ECU name");
    if (code.empty()) throw ParseError("missing code");

    if (type == "DTC") {
        try {
            return std::make_unique<DtcEvent>(ts, ecu, code, severityFromString(value), extra);
        } catch (const std::invalid_argument& e) {
            throw ParseError(e.what());
        }
    }
    if (type == "SENSOR") {
        return std::make_unique<SensorEvent>(ts, ecu, code, parseNumber(value), extra);
    }
    throw ParseError("unknown event type: " + type);
}

ParseResult parseStream(std::istream& in) {
    ParseResult result;
    std::string line;
    std::size_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        const std::string t = trim(line);
        if (t.empty() || t[0] == '#' || t.rfind("timestamp,", 0) == 0) continue;
        try {
            result.events.push_back(parseLine(t));
        } catch (const ParseError& e) {
            result.errors.push_back("line " + std::to_string(lineNo) + ": " + e.what());
        }
    }
    return result;
}

}  // namespace diag

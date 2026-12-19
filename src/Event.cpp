#include "diag/Event.hpp"

#include <sstream>
#include <stdexcept>

namespace diag {

std::string toString(Severity s) {
    switch (s) {
        case Severity::Info: return "INFO";
        case Severity::Warning: return "WARNING";
        case Severity::Critical: return "CRITICAL";
    }
    return "UNKNOWN";
}

Severity severityFromString(const std::string& text) {
    if (text == "INFO") return Severity::Info;
    if (text == "WARNING") return Severity::Warning;
    if (text == "CRITICAL") return Severity::Critical;
    throw std::invalid_argument("unknown severity: " + text);
}

Event::Event(std::string timestamp, std::string ecu, std::string code)
    : timestamp_(std::move(timestamp)), ecu_(std::move(ecu)), code_(std::move(code)) {}

DtcEvent::DtcEvent(std::string timestamp, std::string ecu, std::string code,
                   Severity severity, std::string description)
    : Event(std::move(timestamp), std::move(ecu), std::move(code)),
      severity_(severity),
      description_(std::move(description)) {}

std::string DtcEvent::describe() const {
    std::ostringstream os;
    os << timestamp() << "  " << ecu() << "  DTC " << code() << " ["
       << toString(severity_) << "] " << description_;
    return os.str();
}

SensorEvent::SensorEvent(std::string timestamp, std::string ecu, std::string code,
                         double value, std::string unit)
    : Event(std::move(timestamp), std::move(ecu), std::move(code)),
      value_(value),
      unit_(std::move(unit)) {}

std::string SensorEvent::describe() const {
    std::ostringstream os;
    os << timestamp() << "  " << ecu() << "  " << code() << " = " << value_ << " " << unit_;
    return os.str();
}

}  // namespace diag

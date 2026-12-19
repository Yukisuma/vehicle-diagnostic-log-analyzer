#pragma once
#include <optional>
#include <string>

namespace diag {

enum class Severity { Info, Warning, Critical };

std::string toString(Severity s);
// Throws std::invalid_argument for unknown values.
Severity severityFromString(const std::string& text);

// Abstract base class for everything an ECU can report.
class Event {
public:
    Event(std::string timestamp, std::string ecu, std::string code);
    virtual ~Event() = default;

    const std::string& timestamp() const { return timestamp_; }
    const std::string& ecu() const { return ecu_; }
    const std::string& code() const { return code_; }

    virtual std::string type() const = 0;                       // "DTC" or "SENSOR"
    virtual std::optional<Severity> severity() const = 0;       // DTC only
    virtual std::optional<double> numericValue() const = 0;     // SENSOR only
    virtual std::string extra() const = 0;                      // description or unit
    virtual std::string describe() const = 0;                   // human readable line

private:
    std::string timestamp_;
    std::string ecu_;
    std::string code_;
};

// Diagnostic Trouble Code (e.g. P0300 - random misfire detected).
class DtcEvent : public Event {
public:
    DtcEvent(std::string timestamp, std::string ecu, std::string code,
             Severity severity, std::string description);

    std::string type() const override { return "DTC"; }
    std::optional<Severity> severity() const override { return severity_; }
    std::optional<double> numericValue() const override { return std::nullopt; }
    std::string extra() const override { return description_; }
    std::string describe() const override;

private:
    Severity severity_;
    std::string description_;
};

// Numeric sensor sample (e.g. ENGINE_RPM = 3200 rpm).
class SensorEvent : public Event {
public:
    SensorEvent(std::string timestamp, std::string ecu, std::string code,
                double value, std::string unit);

    std::string type() const override { return "SENSOR"; }
    std::optional<Severity> severity() const override { return std::nullopt; }
    std::optional<double> numericValue() const override { return value_; }
    std::string extra() const override { return unit_; }
    std::string describe() const override;

private:
    double value_;
    std::string unit_;
};

}  // namespace diag

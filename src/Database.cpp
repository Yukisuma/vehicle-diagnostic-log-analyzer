#include "diag/Database.hpp"

#include <sqlite3.h>

#include <stdexcept>

namespace diag {
namespace {

// RAII prepared statement.
class Stmt {
public:
    Stmt(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK)
            throw std::runtime_error(std::string("SQL prepare failed: ") + sqlite3_errmsg(db));
    }
    ~Stmt() { sqlite3_finalize(stmt_); }
    Stmt(const Stmt&) = delete;
    Stmt& operator=(const Stmt&) = delete;

    void bind(int i, const std::string& v) {
        sqlite3_bind_text(stmt_, i, v.c_str(), -1, SQLITE_TRANSIENT);
    }
    void bind(int i, double v) { sqlite3_bind_double(stmt_, i, v); }
    void bind(int i, const std::optional<std::string>& v) {
        if (v) bind(i, *v); else sqlite3_bind_null(stmt_, i);
    }
    void bind(int i, const std::optional<double>& v) {
        if (v) bind(i, *v); else sqlite3_bind_null(stmt_, i);
    }
    void reset() {
        sqlite3_reset(stmt_);
        sqlite3_clear_bindings(stmt_);
    }
    bool step() {
        const int rc = sqlite3_step(stmt_);
        if (rc == SQLITE_ROW) return true;
        if (rc == SQLITE_DONE) return false;
        throw std::runtime_error(std::string("SQL step failed: ") + sqlite3_errmsg(db_));
    }
    std::string text(int c) const {
        const unsigned char* t = sqlite3_column_text(stmt_, c);
        return t ? reinterpret_cast<const char*>(t) : "";
    }
    double real(int c) const { return sqlite3_column_double(stmt_, c); }
    long long integer(int c) const { return sqlite3_column_int64(stmt_, c); }
    bool isNull(int c) const { return sqlite3_column_type(stmt_, c) == SQLITE_NULL; }

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

Database::Row readRow(const Stmt& s) {
    Database::Row r;
    r.timestamp = s.text(0);
    r.ecu = s.text(1);
    r.type = s.text(2);
    r.code = s.text(3);
    r.severity = s.text(4);
    if (!s.isNull(5)) r.value = s.real(5);
    r.extra = s.text(6);
    return r;
}

constexpr const char* kRowColumns = "ts, ecu, type, code, severity, value, extra";

}  // namespace

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        const std::string msg = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("cannot open database: " + msg);
    }
    exec("CREATE TABLE IF NOT EXISTS events ("
         " id INTEGER PRIMARY KEY AUTOINCREMENT,"
         " ts TEXT NOT NULL, ecu TEXT NOT NULL, type TEXT NOT NULL, code TEXT NOT NULL,"
         " severity TEXT, value REAL, extra TEXT);"
         "CREATE INDEX IF NOT EXISTS idx_events_code ON events(type, code);"
         "CREATE INDEX IF NOT EXISTS idx_events_ecu ON events(ecu);");
}

Database::~Database() { sqlite3_close(db_); }

void Database::exec(const std::string& sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        const std::string msg = err ? err : "unknown error";
        sqlite3_free(err);
        throw std::runtime_error("SQL error: " + msg);
    }
}

void Database::insertAll(const std::vector<std::unique_ptr<Event>>& events) {
    exec("BEGIN");
    try {
        Stmt s(db_, "INSERT INTO events (ts, ecu, type, code, severity, value, extra)"
                    " VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)");
        for (const auto& e : events) {
            s.bind(1, e->timestamp());
            s.bind(2, e->ecu());
            s.bind(3, e->type());
            s.bind(4, e->code());
            std::optional<std::string> sev;
            if (e->severity()) sev = toString(*e->severity());
            s.bind(5, sev);
            s.bind(6, e->numericValue());
            s.bind(7, e->extra());
            s.step();
            s.reset();
        }
        exec("COMMIT");
    } catch (...) {
        exec("ROLLBACK");
        throw;
    }
}

long long Database::totalEvents() const {
    Stmt s(db_, "SELECT COUNT(*) FROM events");
    s.step();
    return s.integer(0);
}

std::vector<std::pair<std::string, long long>> Database::countByEcu() const {
    Stmt s(db_, "SELECT ecu, COUNT(*) FROM events GROUP BY ecu ORDER BY COUNT(*) DESC, ecu");
    std::vector<std::pair<std::string, long long>> out;
    while (s.step()) out.emplace_back(s.text(0), s.integer(1));
    return out;
}

std::vector<std::pair<std::string, long long>> Database::topDtcs(int limit) const {
    Stmt s(db_, "SELECT code, COUNT(*) AS n FROM events WHERE type = 'DTC'"
                " GROUP BY code ORDER BY n DESC, code LIMIT ?1");
    s.bind(1, static_cast<double>(limit));
    std::vector<std::pair<std::string, long long>> out;
    while (s.step()) out.emplace_back(s.text(0), s.integer(1));
    return out;
}

std::optional<Database::SensorStats> Database::sensorStats(const std::string& code) const {
    Stmt s(db_, "SELECT COUNT(*), MIN(value), MAX(value), AVG(value) FROM events"
                " WHERE type = 'SENSOR' AND code = ?1");
    s.bind(1, code);
    s.step();
    if (s.integer(0) == 0) return std::nullopt;
    return SensorStats{s.integer(0), s.real(1), s.real(2), s.real(3)};
}

std::vector<Database::Row> Database::findDtcs(const std::optional<std::string>& severity,
                                              const std::optional<std::string>& ecu) const {
    const std::string sql = std::string("SELECT ") + kRowColumns +
        " FROM events WHERE type = 'DTC'"
        " AND (?1 IS NULL OR severity = ?1) AND (?2 IS NULL OR ecu = ?2) ORDER BY ts";
    Stmt s(db_, sql.c_str());
    s.bind(1, severity);
    s.bind(2, ecu);
    std::vector<Row> out;
    while (s.step()) out.push_back(readRow(s));
    return out;
}

std::vector<Database::Row> Database::outOfRange(const std::string& code,
                                                std::optional<double> min,
                                                std::optional<double> max) const {
    const std::string sql = std::string("SELECT ") + kRowColumns +
        " FROM events WHERE type = 'SENSOR' AND code = ?1"
        " AND ((?2 IS NOT NULL AND value < ?2) OR (?3 IS NOT NULL AND value > ?3)) ORDER BY ts";
    Stmt s(db_, sql.c_str());
    s.bind(1, code);
    s.bind(2, min);
    s.bind(3, max);
    std::vector<Row> out;
    while (s.step()) out.push_back(readRow(s));
    return out;
}

}  // namespace diag

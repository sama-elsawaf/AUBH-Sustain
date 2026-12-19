#pragma once

#include <sqlite3.h>

#include <string>

namespace proof30 {

// Thin RAII wrapper over a SQLite connection. Throws std::runtime_error on failure.
class Database {
public:
    // Use ":memory:" for tests.
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void exec(const std::string& sql);
    sqlite3* handle() const { return db_; }

    // Single-value helper, e.g. scalarInt("SELECT COUNT(*) FROM reading").
    long long scalarInt(const std::string& sql);

private:
    sqlite3* db_ = nullptr;
};

// Applies any migrations not yet recorded in schema_migrations. Safe to call on every start.
// Returns the number of migrations applied this call.
int migrate(Database& db);

}  // namespace proof30

#include <string>
#include <vector>

#include "db/database.h"

namespace proof30 {
namespace {

struct Migration {
    int version;
    const char* sql;
};

// Schema follows the PRD core data entities. Add new migrations at the end; never edit applied ones.
const std::vector<Migration> kMigrations = {
    {1, R"SQL(
CREATE TABLE building (
    id        INTEGER PRIMARY KEY,
    name      TEXT NOT NULL UNIQUE,
    location  TEXT,
    map_x     REAL,            -- position on the 2D campus diagram
    map_y     REAL
);

CREATE TABLE meter (
    id          INTEGER PRIMARY KEY,
    building_id INTEGER REFERENCES building(id),
    parent_id   INTEGER REFERENCES meter(id),   -- meter hierarchy (panel -> main incomer)
    name        TEXT NOT NULL,
    unit        TEXT NOT NULL DEFAULT 'kWh',
    multiplier  REAL,                           -- NULL = unconfirmed, must stay visibly missing
    multiplier_confirmed INTEGER NOT NULL DEFAULT 0
);

-- Raw and cleaned values are both kept. Nothing is silently corrected.
CREATE TABLE reading (
    id          INTEGER PRIMARY KEY,
    meter_id    INTEGER NOT NULL REFERENCES meter(id),
    ts          TEXT NOT NULL,                  -- ISO 8601 UTC
    raw_value   REAL,
    value_kwh   REAL,                           -- normalised unit, NULL if unresolved
    source      TEXT NOT NULL,                  -- 'workbook_2025', 'device', ...
    quality_flag TEXT NOT NULL DEFAULT 'ok'     -- ok, missing, duplicate, negative, extreme, unit_unresolved, overlap
);
CREATE INDEX idx_reading_meter_ts ON reading(meter_id, ts);

CREATE TABLE device_reading (
    id          INTEGER PRIMARY KEY,
    device_id   TEXT NOT NULL,
    ts          TEXT NOT NULL,
    presence    INTEGER,
    temperature_c REAL,
    humidity_pct  REAL,
    light_lux     REAL,
    power_w       REAL,
    co2_ppm       REAL
);
CREATE INDEX idx_device_reading_ts ON device_reading(device_id, ts);

CREATE TABLE intervention (
    id              INTEGER PRIMARY KEY,
    name            TEXT NOT NULL,
    category        TEXT NOT NULL,              -- efficiency, solar, vegetation, ...
    capex_bhd       REAL NOT NULL DEFAULT 0,
    opex_bhd_year   REAL NOT NULL DEFAULT 0,
    life_years      INTEGER,
    annual_kwh_saved REAL NOT NULL DEFAULT 0,
    annual_co2_kg   REAL NOT NULL DEFAULT 0,
    depends_on      TEXT,                       -- JSON array of intervention ids
    excludes        TEXT,                       -- JSON array of mutually exclusive ids
    evidence_status TEXT NOT NULL DEFAULT 'proposed'
        CHECK (evidence_status IN ('proposed','modelled','pilot_supported','verified','rejected'))
);

CREATE TABLE experiment (
    id            INTEGER PRIMARY KEY,
    name          TEXT NOT NULL,
    intervention_id INTEGER REFERENCES intervention(id),
    method        TEXT,
    control_start TEXT, control_end TEXT,
    test_start    TEXT, test_end    TEXT,
    conditions    TEXT,                         -- JSON: weather, occupancy, room, equipment
    safety_constraints TEXT,
    control_kwh   REAL,
    test_kwh      REAL,
    result_kwh_saved REAL,
    limitations   TEXT
);

CREATE TABLE passport (
    id            INTEGER PRIMARY KEY,
    intervention_id INTEGER NOT NULL REFERENCES intervention(id),
    experiment_id INTEGER REFERENCES experiment(id),
    savings_kwh   REAL,
    emissions_kg  REAL,
    assumptions   TEXT,                         -- JSON
    evidence_source TEXT,
    owner         TEXT,
    approval_status TEXT NOT NULL DEFAULT 'proposed'
        CHECK (approval_status IN ('proposed','modelled','pilot_supported','verified','rejected')),
    -- a pilot status requires a linked experiment
    CHECK (approval_status NOT IN ('pilot_supported','verified') OR experiment_id IS NOT NULL)
);

CREATE TABLE scenario (
    id           INTEGER PRIMARY KEY,
    baseline_id  INTEGER,
    name         TEXT NOT NULL,                 -- base, pessimistic, optimistic
    assumptions  TEXT NOT NULL,                 -- JSON
    version      INTEGER NOT NULL DEFAULT 1,
    created_at   TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE scenario_result (
    id           INTEGER PRIMARY KEY,
    scenario_id  INTEGER NOT NULL REFERENCES scenario(id) ON DELETE CASCADE,
    year         INTEGER NOT NULL CHECK (year BETWEEN 1 AND 5),
    demand_kwh   REAL, solar_kwh REAL,
    electricity_co2_kg REAL, other_co2_kg REAL,   -- non-electricity emissions kept separate
    capex_bhd    REAL, opex_bhd REAL, budget_bhd REAL,
    UNIQUE (scenario_id, year)
);

CREATE TABLE audit_log (
    id       INTEGER PRIMARY KEY,
    ts       TEXT NOT NULL DEFAULT (datetime('now')),
    actor    TEXT,
    action   TEXT NOT NULL,
    entity   TEXT,
    entity_id INTEGER,
    detail   TEXT
);
)SQL"},
};

}  // namespace

int migrate(Database& db) {
    db.exec("CREATE TABLE IF NOT EXISTS schema_migrations ("
            "version INTEGER PRIMARY KEY, applied_at TEXT NOT NULL DEFAULT (datetime('now')));");
    int applied = 0;
    for (const auto& m : kMigrations) {
        if (db.scalarInt("SELECT COUNT(*) FROM schema_migrations WHERE version = " +
                         std::to_string(m.version)) > 0) {
            continue;
        }
        db.exec("BEGIN;");
        try {
            db.exec(m.sql);
            db.exec("INSERT INTO schema_migrations(version) VALUES (" + std::to_string(m.version) + ");");
            db.exec("COMMIT;");
        } catch (...) {
            db.exec("ROLLBACK;");
            throw;
        }
        ++applied;
    }
    return applied;
}

}  // namespace proof30

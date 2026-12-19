#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "db/database.h"

using proof30::Database;
using proof30::migrate;

TEST_CASE("migrations apply once and are idempotent") {
    Database db(":memory:");
    REQUIRE(migrate(db) >= 1);
    REQUIRE(migrate(db) == 0);
    REQUIRE(db.scalarInt("SELECT COUNT(*) FROM sqlite_master WHERE name='reading'") == 1);
}

TEST_CASE("pilot-supported passport requires a linked experiment") {
    Database db(":memory:");
    migrate(db);
    db.exec("INSERT INTO intervention(id, name, category) VALUES (1, 'LED retrofit', 'efficiency');");

    REQUIRE_THROWS_AS(
        db.exec("INSERT INTO passport(intervention_id, approval_status) VALUES (1, 'pilot_supported');"),
        std::runtime_error);
    REQUIRE_NOTHROW(
        db.exec("INSERT INTO passport(intervention_id, approval_status) VALUES (1, 'modelled');"));
}

TEST_CASE("invalid evidence status is rejected") {
    Database db(":memory:");
    migrate(db);
    REQUIRE_THROWS_AS(
        db.exec("INSERT INTO intervention(name, category, evidence_status) VALUES ('x','y','made_up');"),
        std::runtime_error);
}

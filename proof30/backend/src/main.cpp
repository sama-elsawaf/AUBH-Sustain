#include <drogon/drogon.h>

#include <cstdlib>
#include <iostream>

#include "db/database.h"

int main() {
    const char* dbEnv = std::getenv("PROOF30_DB");
    const std::string dbPath = dbEnv ? dbEnv : "proof30.db";
    const char* webEnv = std::getenv("PROOF30_WEB_ROOT");
    const std::string webRoot = webEnv ? webEnv : "../frontend/dist";

    try {
        proof30::Database db(dbPath);
        int applied = proof30::migrate(db);
        std::cout << "Database ready (" << dbPath << "), migrations applied: " << applied << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Startup failed: " << e.what() << "\n";
        return 1;
    }

    using namespace drogon;

    app().registerHandler(
        "/api/health",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            Json::Value body;
            body["status"] = "ok";
            body["service"] = "proof30";
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        {Get});

    // Serves the built React app, so the whole demo is one process on one laptop (offline).
    app().setDocumentRoot(webRoot);
    app().addListener("0.0.0.0", 8080);
    app().run();
    return 0;
}

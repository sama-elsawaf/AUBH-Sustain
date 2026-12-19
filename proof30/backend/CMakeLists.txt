cmake_minimum_required(VERSION 3.20)
project(proof30_backend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SQLite3 REQUIRED)

# Core library: all business logic (db, ingest, quality, analytics, optimiser...).
# It has no HTTP dependency so it can be unit tested on its own.
add_library(proof30_core
    src/db/database.cpp
    src/db/migrations.cpp
)
target_include_directories(proof30_core PUBLIC src)
target_link_libraries(proof30_core PUBLIC SQLite::SQLite3)
target_compile_options(proof30_core PRIVATE -Wall -Wextra -Wpedantic)

# HTTP server: only built when Drogon is installed, so tests and CI work without it.
find_package(Drogon QUIET)
if(Drogon_FOUND)
    add_executable(proof30_server src/main.cpp)
    target_link_libraries(proof30_server PRIVATE proof30_core Drogon::Drogon)
else()
    message(WARNING "Drogon not found: skipping proof30_server (core library and tests still build)")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

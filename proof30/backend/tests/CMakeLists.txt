find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    include(FetchContent)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.4)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

add_executable(proof30_tests test_database.cpp)
target_link_libraries(proof30_tests PRIVATE proof30_core Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(proof30_tests)

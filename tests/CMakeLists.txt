include(FetchContent)

# Download GoogleTest at configure time, so nobody has to install it by hand.
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(googletest)

add_executable(v2g_tests
    test_units.cpp
    test_csv_loader.cpp
    test_vehicle_charger.cpp
    test_compliance.cpp
    test_scheduler_behaviour.cpp
)
target_link_libraries(v2g_tests PRIVATE v2g_core GTest::gtest_main)

# Register every TEST() with CTest, so `ctest` runs and reports each one.
include(GoogleTest)
gtest_discover_tests(v2g_tests)

add_executable(backtest_tests backtester_test.cpp csv_test.cpp strategy_test.cpp)
target_link_libraries(backtest_tests PRIVATE backtest GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(backtest_tests)

add_test(NAME cli_demo COMMAND backtest_cli)
add_test(NAME cli_csv COMMAND backtest_cli "${PROJECT_SOURCE_DIR}/data/prices.csv")
set_tests_properties(cli_csv PROPERTIES PASS_REGULAR_EXPRESSION "Final equity: 9671[.]12")
add_test(NAME cli_missing_file COMMAND backtest_cli "${CMAKE_CURRENT_BINARY_DIR}/missing.csv")
set_tests_properties(cli_missing_file PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_historical_comparison COMMAND backtest_cli --compare --trades
    "${PROJECT_SOURCE_DIR}/data/btcusdt-2024-01.csv")
set_tests_properties(cli_historical_comparison PROPERTIES
    PASS_REGULAR_EXPRESSION "2024-01-02,BUY,44946[.]91,")

add_test(NAME cli_stdin_parameters COMMAND "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:backtest_cli>" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_stdin.cmake")

foreach(argument IN ITEMS "--fast 0" "--slow -2" "--fast 5.5" "--slow 2" "--cash 0"
                          "--fee 1" "--fee nan" "--fee 1abc" "--fee" "--unknown")
    separate_arguments(parts UNIX_COMMAND "${argument}")
    string(MAKE_C_IDENTIFIER "${argument}" name)
    add_test(NAME "cli_rejects${name}" COMMAND backtest_cli ${parts})
    set_tests_properties("cli_rejects${name}" PROPERTIES WILL_FAIL TRUE)
endforeach()

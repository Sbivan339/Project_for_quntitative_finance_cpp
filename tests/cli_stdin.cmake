set(input "${CMAKE_CURRENT_BINARY_DIR}/cli-four-closes.csv")
file(WRITE "${input}" "close\n100\n110\n200\n220\n")
execute_process(
    COMMAND "${CLI}" - --compare --cash 1000 --fee 0 --fast 1 --slow 2 --trades
    INPUT_FILE "${input}" OUTPUT_VARIABLE report ERROR_VARIABLE error RESULT_VARIABLE status
)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "CLI failed: ${error}")
endif()
foreach(expected IN ITEMS
    "Final equity +1100[.]00 +2000[.]00"
    "Max drawdown [(]%[)] +0[.]00 +0[.]00"
    "2,BUY,200,5,0" "1,BUY,110,")
    if(NOT report MATCHES "${expected}")
        message(FATAL_ERROR "Expected '${expected}' in:\n${report}")
    endif()
endforeach()

foreach(mode IN ITEMS --check --tokens --ast --classify --ansi)
    execute_process(
        COMMAND "${BMINOR}" ${mode} "${FILE}"
        WORKING_DIRECTORY "${DIR}"
        RESULT_VARIABLE status
        OUTPUT_QUIET
        ERROR_QUIET)
    if(NOT (status EQUAL 0 OR status EQUAL 1))
        message(FATAL_ERROR "bminor ${mode} ${FILE} ended with '${status}'")
    endif()
endforeach()

set(html_output "${OUTPUT_DIR}/${FILE}.html")
file(REMOVE "${html_output}")
execute_process(
    COMMAND "${BMINOR}" --html "${FILE}" -o "${html_output}"
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE status
    OUTPUT_QUIET
    ERROR_QUIET)
if(NOT (status EQUAL 0 OR status EQUAL 1) OR NOT EXISTS "${html_output}")
    message(FATAL_ERROR "bminor --html ${FILE} ended with '${status}' or wrote no file")
endif()

execute_process(
    COMMAND "${BMINOR}" --check "${FILE}"
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors)
if(NOT status EQUAL EXPECTED_STATUS)
    message(FATAL_ERROR "bminor --check ${FILE} ended with ${status}, expected ${EXPECTED_STATUS}\n${errors}")
endif()

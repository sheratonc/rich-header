# Runs a tool and compares its stdout, stderr and exit code with golden files.
#
#   cmake -DTOOL=<exe> -DARGS=<arg|arg|...> -DWORKDIR=<dir>
#         -DEXPECTED=<file> -DEXPECTED_RC=<code> -P run_golden.cmake
#
# Arguments are separated by '|' so they survive add_test(). stdout must
# match EXPECTED (name.txt). stderr must match name.stderr.txt next to it
# if that file exists, and must be empty otherwise. Line endings are
# normalized, so the same golden files work on Windows and Unix.

string(REPLACE "|" ";" args "${ARGS}")
execute_process(
    COMMAND "${TOOL}" ${args}
    WORKING_DIRECTORY "${WORKDIR}"
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE actual_err
    RESULT_VARIABLE rc
    ENCODING UTF8)

if(NOT rc STREQUAL EXPECTED_RC)
    message(FATAL_ERROR "exit code was ${rc}, expected ${EXPECTED_RC}\nstderr: ${actual_err}")
endif()

get_filename_component(name "${EXPECTED}" NAME_WE)
get_filename_component(dir "${EXPECTED}" DIRECTORY)

function(compare actual expected_file label)
    if(EXISTS "${expected_file}")
        file(READ "${expected_file}" expected)
    else()
        set(expected "")
    endif()
    string(REPLACE "\r\n" "\n" actual "${actual}")
    string(REPLACE "\r\n" "\n" expected "${expected}")
    if(NOT actual STREQUAL expected)
        get_filename_component(file_name "${expected_file}" NAME)
        file(WRITE "actual-${file_name}" "${actual}")
        message(FATAL_ERROR "${label} differs from ${expected_file}\n"
                            "actual ${label} written to ${CMAKE_CURRENT_BINARY_DIR}/actual-${file_name}")
    endif()
endfunction()

compare("${actual}" "${EXPECTED}" "stdout")
compare("${actual_err}" "${dir}/${name}.stderr.txt" "stderr")

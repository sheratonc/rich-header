cmake_minimum_required(VERSION 3.15)
project(rich_header CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(rich-header src/main.cpp)

if(MSVC)
    set(warnings /W4 /permissive-)
else()
    set(warnings -Wall -Wextra -Wpedantic)
endif()
target_compile_options(rich-header PRIVATE ${warnings})

# Tests: unit tests (MD5 test vectors, the checksum, malformed headers, the
# product table, random damage to a fixture) and golden-file comparisons
# against the fixtures in tests/fixtures (see tests/fixtures/build.cmd).
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR AND NOT CMAKE_CROSSCOMPILING)
    enable_testing()

    add_executable(test_rich tests/test_rich.cpp)
    target_compile_options(test_rich PRIVATE ${warnings})
    add_test(NAME unit COMMAND test_rich ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures)

    function(golden_test name expected_rc args)
        add_test(NAME ${name}
                 COMMAND ${CMAKE_COMMAND}
                         -DTOOL=$<TARGET_FILE:rich-header>
                         "-DARGS=${args}"
                         -DWORKDIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
                         -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/${name}.txt
                         -DEXPECTED_RC=${expected_rc}
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_golden.cmake)
    endfunction()
    golden_test(x64 0 "sample64.dll")
    golden_test(x86 0 "sample32.dll")
    golden_test(corrupt 0 "corrupt64.dll")
    golden_test(rust-link 0 "rust-link.exe")
    golden_test(no-rich 0 "rust-lld.exe")
    golden_test(json 0 "--json|sample64.dll")
    golden_test(json-many 1 "--json|corrupt64.dll|rust-lld.exe|sample_c.c")
    golden_test(hash 0 "--hash|sample64.dll|sample32.dll|corrupt64.dll|rust-link.exe|rust-lld.exe")
    golden_test(many 0 "sample32.dll|rust-lld.exe")
    golden_test(color 0 "--color=always|corrupt64.dll")
    golden_test(no-color-json 0 "--color=always|--json|rust-lld.exe")
    golden_test(not-pe 1 "sample_c.c")
    golden_test(missing-file 1 "does-not-exist.dll")
    golden_test(usage 2 "")
    golden_test(bad-color 2 "--color=rainbow|sample64.dll")
    golden_test(json-and-hash 2 "--json|--hash|sample64.dll")
    golden_test(unknown-option 2 "--verbose|sample64.dll")
endif()

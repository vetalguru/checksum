include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
  URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
)
FetchContent_MakeAvailable(googletest)

add_executable(tests test_crc.cpp test_cli.cpp)
target_link_libraries(tests PRIVATE checksum::crc checksum_cli gtest gtest_main)
target_compile_definitions(tests PRIVATE CHECKSUM_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
if(MSVC)
    # Standard functions such as std::tmpfile() are fine here.
    target_compile_definitions(tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
checksum_set_compiler_options(tests)

include(GoogleTest)
gtest_discover_tests(tests)

# The real program, with its own main() and standard input.
add_test(NAME Program.File COMMAND checksum -a crc32c ${CMAKE_CURRENT_SOURCE_DIR}/data/check.txt)
set_tests_properties(Program.File PROPERTIES PASS_REGULAR_EXPRESSION "^e3069283  .*check.txt")
add_test(NAME Program.WrongOption COMMAND checksum --wrong)
set_tests_properties(Program.WrongOption PROPERTIES WILL_FAIL ON)

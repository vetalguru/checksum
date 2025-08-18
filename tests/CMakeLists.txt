enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)
FetchContent_MakeAvailable(googletest)

add_executable(tests test_crc.cpp)
target_link_libraries(tests PRIVATE gtest gtest_main)
target_include_directories(tests PRIVATE ${CMAKE_SOURCE_DIR}/lib)

include(GoogleTest)
gtest_discover_tests(tests)

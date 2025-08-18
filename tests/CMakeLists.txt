add_subdirectory(${CMAKE_SOURCE_DIR}/thirdparty/googletest googletest-build)

include(GoogleTest)

add_executable(test_crc test_crc.cpp)
target_link_libraries(test_crc PRIVATE gtest gtest_main crc)

gtest_discover_tests(test_crc)

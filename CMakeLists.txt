cmake_minimum_required(VERSION 3.15)
project(checksum CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(crc INTERFACE)
target_include_directories(crc INTERFACE ${CMAKE_SOURCE_DIR}/lib)

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE crc)

enable_testing()
add_subdirectory(tests)

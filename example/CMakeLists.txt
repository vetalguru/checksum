# A project of its own that uses the library. Copy the lines between find_package() and target_link_libraries().
cmake_minimum_required(VERSION 3.16)
project(checksum_example LANGUAGES CXX)

# The installed library, if there is one, otherwise the sources from GitHub.
find_package(checksum 1.0 CONFIG QUIET)
if(NOT checksum_FOUND)
    include(FetchContent)
    FetchContent_Declare(checksum
        GIT_REPOSITORY https://github.com/vetalguru/checksum
        GIT_TAG master) # better a tag or a commit, so that the library does not change by itself
    FetchContent_MakeAvailable(checksum)
endif()

add_executable(example main.cpp)
target_link_libraries(example PRIVATE checksum::crc)

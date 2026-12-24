cmake_minimum_required(VERSION 3.16)

project(checksum
    VERSION 1.0.0
    DESCRIPTION "CRC-32 and CRC-64 in one C++17 header"
    HOMEPAGE_URL "https://github.com/vetalguru/checksum"
    LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CHECKSUM_IS_TOP_LEVEL ON)
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()
else()
    set(CHECKSUM_IS_TOP_LEVEL OFF)
endif()

# A project that uses the library gets only the library.
option(CHECKSUM_BUILD_APP "Build the checksum program" ${CHECKSUM_IS_TOP_LEVEL})
option(CHECKSUM_BUILD_TESTS "Build the tests, downloads GoogleTest" ${CHECKSUM_IS_TOP_LEVEL})
option(CHECKSUM_INSTALL "Add the installation rules" ${CHECKSUM_IS_TOP_LEVEL})
option(CHECKSUM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(GNUInstallDirs)

add_library(crc INTERFACE)
add_library(checksum::crc ALIAS crc)
target_compile_features(crc INTERFACE cxx_std_17)
target_include_directories(crc INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/lib/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/checksum>)

# For the code of this repository only, never for the projects that use the library.
function(checksum_set_compiler_options target)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF EXPORT_COMPILE_COMMANDS ON)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 $<$<BOOL:${CHECKSUM_WARNINGS_AS_ERRORS}>:/WX>)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wcast-align
            $<$<BOOL:${CHECKSUM_WARNINGS_AS_ERRORS}>:-Werror>)
    endif()
endfunction()

if(CHECKSUM_BUILD_APP OR CHECKSUM_BUILD_TESTS)
    add_library(checksum_cli STATIC app/cli.cpp)
    target_include_directories(checksum_cli PUBLIC app)
    target_link_libraries(checksum_cli PRIVATE crc)
    target_compile_definitions(checksum_cli PRIVATE CHECKSUM_VERSION="${PROJECT_VERSION}")
    checksum_set_compiler_options(checksum_cli)

    add_executable(${PROJECT_NAME} app/main.cpp)
    target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
    target_link_libraries(${PROJECT_NAME} PRIVATE checksum_cli)
    checksum_set_compiler_options(${PROJECT_NAME})
endif()

if(CHECKSUM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CHECKSUM_INSTALL)
    include(CMakePackageConfigHelpers)
    set(package_dir ${CMAKE_INSTALL_LIBDIR}/cmake/checksum)

    install(FILES lib/include/crc.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/checksum)
    install(TARGETS crc EXPORT checksum-targets)
    install(EXPORT checksum-targets
        FILE checksum-config.cmake
        NAMESPACE checksum::
        DESTINATION ${package_dir})
    write_basic_package_version_file(${PROJECT_BINARY_DIR}/checksum-config-version.cmake
        COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
    install(FILES ${PROJECT_BINARY_DIR}/checksum-config-version.cmake DESTINATION ${package_dir})
    if(CHECKSUM_BUILD_APP)
        install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()
endif()

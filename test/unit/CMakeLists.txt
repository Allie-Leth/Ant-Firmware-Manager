# Unit Test Project CMakeLists.txt
#
# Build and run unit tests with mock HAL on host (Linux)
#
# Usage:
#   cd test/unit
#   idf.py build
#   ./build/fwmgr_unit_tests.elf

cmake_minimum_required(VERSION 3.16)

# Set target to linux for host-based testing
set(IDF_TARGET "linux")

# Include ESP-IDF CMake
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Add component directories (relative to this CMakeLists.txt)
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../components"
)

project(fwmgr_unit_tests)

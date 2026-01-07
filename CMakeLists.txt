# ant-nexus-fwmgr - Minimal Firmware Manager
# Lives in factory partition, applies staged firmware updates
#
# Minimum CMake version required by ESP-IDF 5.4.1
cmake_minimum_required(VERSION 3.16)

# Include ESP-IDF build system before project()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Project definition
project(ant-nexus-fwmgr)

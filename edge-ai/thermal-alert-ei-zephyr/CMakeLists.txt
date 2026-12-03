# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.5)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(thermal_alert_ei_zephyr)

# 2. Add the Edge Impulse SDK
include(edge-impulse-sdk/cmake/utils.cmake)
add_subdirectory(edge-impulse-sdk/cmake/zephyr)

# 3. Add model source files and application sources
target_sources(app PRIVATE
    tflite-model/tflite_learn_1092364_3_compiled.cpp
    src/main.cpp
    src/encoder_sim.c
    src/actuators.c
)

# 4. Include directories
target_include_directories(app PRIVATE . src)

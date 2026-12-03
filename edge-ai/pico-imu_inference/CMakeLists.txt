# SPDX-License-Identifier: Apache-2.0

# 1. Basic Zephyr project setup
cmake_minimum_required(VERSION 3.20.5)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(imu_real_inference)

# 2. Add the Edge Impulse SDK as a subdirectory.
#    This includes the TFLite model source files and other dependencies.
include(edge-impulse-sdk/cmake/utils.cmake)
add_subdirectory(edge-impulse-sdk/cmake/zephyr)

# 3. Add model source files and the main application source file to the target.
#    In Zephyr, using target_sources(app ...) automatically creates the 'app' target.

#    Add the model source files explicitly.
target_sources(app PRIVATE
    tflite-model/check_version.cpp
    tflite-model/tflite_learn_1089196_3_compiled.cpp
)

#    Add the main source file (main.cpp).
#    If the file is in the 'src' folder:
target_sources(app PRIVATE src/main.cpp)
#    If the file is in the project root directory:
#    target_sources(app PRIVATE main.cpp)

# 4. Specify include directories.
#    Add the project root directory to the include path.
target_include_directories(app PRIVATE .)
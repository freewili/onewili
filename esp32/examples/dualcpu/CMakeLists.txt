# The ESP32 half of a two-processor FreeWili 2 app. See ../../README.md.
cmake_minimum_required(VERSION 3.16)

# The component and the board's build defaults live two folders up. A project
# of your own points these at wherever it keeps its copy of onewili/esp32.
set(OW_ESP32_DIR "${CMAKE_CURRENT_LIST_DIR}/../..")
set(EXTRA_COMPONENT_DIRS "${OW_ESP32_DIR}/components")
set(SDKCONFIG_DEFAULTS "${OW_ESP32_DIR}/sdkconfig.defaults;${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")

set(PROJECT_VER "1")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(dualcpu_esp32)

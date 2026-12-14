cmake_minimum_required(VERSION 3.13)

# ---------------------------------------------------------------------------
# Board / SDK selection (must be set before pico_sdk_import.cmake)
# ---------------------------------------------------------------------------
set(PICO_BOARD pico2_w CACHE STRING "Target board")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Target platform")

# Use a local SDK if PICO_SDK_PATH is given (CMake variable or environment),
# otherwise download the pinned SDK release at configure time.
if (NOT PICO_SDK_PATH AND NOT DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_FETCH_FROM_GIT ON)
    set(PICO_SDK_FETCH_FROM_GIT_TAG 2.3.1)
endif ()

include(pico_sdk_import.cmake)

project(piscanner C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

if (PICO_SDK_VERSION_STRING VERSION_LESS "2.1.0")
    message(FATAL_ERROR "pico-sdk 2.1.0 or later is required (found ${PICO_SDK_VERSION_STRING})")
endif ()

pico_sdk_init()

# ---------------------------------------------------------------------------
# Firmware
# ---------------------------------------------------------------------------
add_executable(piscanner
    src/main.c
)

target_include_directories(piscanner PRIVATE src)

target_compile_options(piscanner PRIVATE -Wall -Wextra -Werror)

target_compile_definitions(piscanner PRIVATE
    PISCANNER_VERSION="0.1.0"
)

target_link_libraries(piscanner
    pico_stdlib
    hardware_uart
    hardware_gpio
    hardware_watchdog
    pico_cyw43_arch_none   # on-board LED only, radio stays off
)

# Debug logs go to UART0 (GP0/GP1) -> Raspberry Pi Debug Probe.
# The Pico's own USB port is reserved for the HID keyboard / CDC device (M4).
pico_enable_stdio_uart(piscanner 1)
pico_enable_stdio_usb(piscanner 0)

pico_set_program_name(piscanner "PIScanner")
pico_set_program_version(piscanner "0.1.0")

pico_add_extra_outputs(piscanner)   # .uf2, .bin, .hex, .dis, .map

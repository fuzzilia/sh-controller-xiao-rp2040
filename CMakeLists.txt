cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(sh_controller_xiao_rp2040_project C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

set(FAMILY rp2040)
set(BOARD pico_sdk)
set(TINYUSB_FAMILY_PROJECT_NAME_PREFIX "tinyusb_dev_")

add_executable(sh_controller_xiao_rp2040)

target_sources(sh_controller_xiao_rp2040 PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/main.cpp
        ${CMAKE_CURRENT_LIST_DIR}/usb_descriptors.c
        ${CMAKE_CURRENT_LIST_DIR}/Hid.cpp
        ${CMAKE_CURRENT_LIST_DIR}/Flash.cpp
        ${CMAKE_CURRENT_LIST_DIR}/Input.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/lib/SHConfig.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/lib/SHController.cpp
)

target_include_directories(sh_controller_xiao_rp2040 PUBLIC 
        ${CMAKE_CURRENT_LIST_DIR} 
        ${CMAKE_CURRENT_LIST_DIR}/src
        ${CMAKE_CURRENT_LIST_DIR}/src/lib
)

pico_enable_stdio_usb(sh_controller_xiao_rp2040 1)
pico_enable_stdio_uart(sh_controller_xiao_rp2040 0)

pico_add_extra_outputs(sh_controller_xiao_rp2040)

target_link_libraries(sh_controller_xiao_rp2040 PUBLIC pico_stdlib pico_unique_id tinyusb_device tinyusb_board hardware_i2c hardware_flash hardware_sync)

# Make sure TinyUSB can find tusb_config.h


# In addition to pico_stdlib required for common PicoSDK functionality, add dependency on tinyusb_device
# for TinyUSB device support and tinyusb_board for the additional board support library used by the example

# Uncomment this line to enable fix for Errata RP2040-E5 (the fix requires use of GPIO 15)
#target_compile_definitions(dev_hid_composite PUBLIC PICO_RP2040_USB_DEVICE_ENUMERATION_FIX=1)

# pico_add_extra_outputs(sh_controller_xiao_rp2040)

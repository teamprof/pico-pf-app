# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# include FreeRTOS path
include(freertos-path.cmake)
# include(${FREERTOS_KERNEL_PATH}/${freertos_port_path})

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
# Build for Pico RP2040
set(PICO_BOARD pico CACHE STRING "Board type")

# Build for Pico2 RP2350
# set(PICO_BOARD pico2 CACHE STRING "Board type")
# set(PICO_PLATFORM rp2350 CACHE STRING "Platform type")
# # set(PICO_PLATFORM rp2350-riscv CACHE STRING "Platform type")


# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

# Pull in FreeRTOS
include("${FREERTOS_KERNEL_PATH}/${freertos_port_path}/FreeRTOS_Kernel_import.cmake")
# include(FreeRTOS_Kernel_import.cmake)

project(app C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1.0

FILE(GLOB app_sources 
    src/*.cpp
    src/thread/*.cpp
    src/peripheral/*.cpp
    src/util/*.cpp
)

add_executable(app 
    ${app_sources}
)

pico_set_program_name(app "app")
pico_set_program_version(app "0.1.0")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(app 1)
pico_enable_stdio_usb(app 0)
# pico_enable_stdio_uart(app 0)
# pico_enable_stdio_usb(app 1)

set_property(TARGET app APPEND_STRING PROPERTY LINK_FLAGS "-Wl,--print-memory-usage")

add_library(freertos INTERFACE)
target_sources(freertos INTERFACE)
target_include_directories(freertos INTERFACE
        ${CMAKE_CURRENT_LIST_DIR}
)
target_link_libraries(freertos INTERFACE
        FreeRTOS-Kernel
        FreeRTOS-Kernel-Heap3
        # FreeRTOS-Kernel-Heap4
)

add_subdirectory(src/lib/pico-ssd1306)


# Add the standard library to the build
target_link_libraries(app
        pico_stdlib
        pico_stdio_usb
        hardware_i2c
        freertos
        pico_ssd1306
)

# Add the standard include files to the build
target_include_directories(app PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(app)


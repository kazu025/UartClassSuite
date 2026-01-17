cmake_minimum_required(VERSION 3.13)

# ---- Pico SDK (standard boilerplate) ----
if (NOT DEFINED ENV{PICO_SDK_PATH})
	message(FATAL_ERROR "PICO_SDK_PATH environment variable not set")
endif()
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(UartDmaSuite_pico C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

# ---- Common library: libUartDma ----
add_library(uartdma
    lib/UartDma.cpp
)

target_include_directories(uartdma PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/lib
	${CMAKE_CURRENT_LIST_DIR}/../common
	)

# UART/DMA/IRQ
target_link_libraries(uartdma PUBLIC
    pico_stdlib
    hardware_uart
    hardware_dma
    hardware_irq
    hardware_sync
)

# ---- App: pico_rx_seqcrc32 ----
add_executable(pico_rx_seqcrc32
    apps/pico_rx_seqcrc32/main.cpp
)

target_link_libraries(pico_rx_seqcrc32
    uartdma
)

pico_enable_stdio_usb(pico_rx_seqcrc32 1)
pico_enable_stdio_uart(pico_rx_seqcrc32 0)

pico_add_extra_outputs(pico_rx_seqcrc32)

# ---- App: pico_tx_seqcrc32 ----
add_executable(pico_tx_seqcrc32
    apps/pico_tx_seqcrc32/main.cpp
)

target_link_libraries(pico_tx_seqcrc32
    uartdma
)

pico_enable_stdio_usb(pico_tx_seqcrc32 1)
pico_enable_stdio_uart(pico_tx_seqcrc32 0)

pico_add_extra_outputs(pico_tx_seqcrc32)

# ---- (Optional) Print build info ----
message(STATUS "PICO_SDK_PATH=$ENV{PICO_SDK_PATH}")
message(STATUS "Configured targets: pico_rx_seqcrc32, pico_tx_seqcrc32")


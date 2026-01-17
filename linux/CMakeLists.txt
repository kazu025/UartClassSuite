cmake_minimum_required(VERSION 3.13)
project(UartDmaSuite_linux C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(${CMAKE_CURRENT_LIST_DIR}/../common)

# --- rx ---
add_executable(rx_seqcrc32
	rx_seqcrc32.cpp
)

target_compile_options(rx_seqcrc32 PRIVATE -Wall -Wextra -O2)

# --- tx ---
add_executable(tx_seqcrc32
	tx_seqcrc32.cpp
)

target_compile_options(tx_seqcrc32 PRIVATE -Wall -Wextra -O2)

# zlib for crc32
find_package(ZLIB REQUIRED)
target_link_libraries(tx_seqcrc32 PRIVATE ZLIB::ZLIB)
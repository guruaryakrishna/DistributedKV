cmake_minimum_required(VERSION 3.16)

project(DistributedKV)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(
    DistributedKV
    src/main.cpp
    src/command.cpp
    src/parser.cpp
    src/server.cpp
)

target_include_directories(
    DistributedKV
    PRIVATE
    include
)

target_link_libraries(
    DistributedKV
    PRIVATE
    ws2_32
)
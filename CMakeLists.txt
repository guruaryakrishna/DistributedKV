cmake_minimum_required(VERSION 3.16)

project(DistributedKV)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(KV_DATA_DIR "${CMAKE_SOURCE_DIR}/data")
file(MAKE_DIRECTORY "${KV_DATA_DIR}")

add_executable(
    DistributedKV
    src/main.cpp
    src/ClientConnection.cpp
    src/FrameDecoder.cpp
    src/StorageEngine.cpp
    src/command.cpp
    src/commandexecutor.cpp
    src/database.cpp
    src/messageframer.cpp
    src/parser.cpp
    src/server.cpp
    src/writeaheadlog.cpp
)

target_include_directories(
    DistributedKV
    PRIVATE
    include
)

target_compile_definitions(
    DistributedKV
    PRIVATE
    KV_DATA_DIR="${KV_DATA_DIR}"
)

target_link_libraries(
    DistributedKV
    PRIVATE
    ws2_32
)

add_executable(
    Client
    tools/client/Client.cpp
    tools/client/CommandEncoder.cpp
    tools/client/RequestIDGenerator.cpp
)

target_include_directories(
    Client
    PRIVATE
    include
    tools/client
)

target_link_libraries(
    Client
    PRIVATE
    ws2_32
    Rpcrt4
)
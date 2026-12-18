# DistributedKV

[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A53.16-064F8C)](https://cmake.org/)
[![Protocol](https://img.shields.io/badge/protocol-TCP-4472C4)](https://en.wikipedia.org/wiki/Transmission_Control_Protocol)
[![Platform](https://img.shields.io/badge/platform-Windows%20%2F%20MinGW-w64-0078D6)](https://www.msys2.org/)

**A C++20 client–server key–value store with length-prefixed TCP framing, a write-ahead log, and startup replay.**

`DistributedKV` is a single-node storage server that exposes an in-memory key–value map over TCP. The name refers to the network-accessible client–server architecture: clients connect to a long-running server process and issue commands on a persistent connection. This repository does **not** implement a distributed cluster — there is no replication, consensus, sharding, or multi-node coordination.

## Overview

The server accepts TCP connections, extracts length-prefixed request frames, decodes and validates them, executes `SET`, `GET`, or `DELETE` against an in-memory map, and writes mutating operations to a write-ahead log (WAL). On startup it replays the WAL to reconstruct the map.

The repository is organized around a systems-programming goal: assemble a network-accessible, persistent store from standard C++20 facilities and the Windows socket API, with networking, framing, decoding, parsing, execution, and storage kept in separate components.

What is technically interesting in the implementation:

- **Stream-oriented networking.** TCP is a byte stream, so a length-prefixed application frame is used to recover request boundaries across partial reads.
- **A layered request pipeline.** `ClientConnection` drives `MessageFramer` → `FrameDecoder` → `Parser`/`ParseResult` → `Command`. `StorageEngine` then appends SET/DELETE to the `WriteAheadLog` and dispatches execution through `CommandExecutor` to `DataBase`.
- **Defensive framing.** Length fields are interpreted as big-endian 32-bit integers and checked against compile-time limits before a frame is extracted.
- **Write-ahead logging.** `SET` and `DELETE` commands are serialized to a binary log and flushed before the in-memory map is modified.
- **Recovery by replay.** The WAL is read back at startup and its commands are re-executed into a fresh `DataBase`.
- **Explicit error paths.** Socket, framing, parsing, and WAL failures throw exceptions rather than being silently ignored.

## Architecture

```mermaid
flowchart LR
    subgraph CLIENT["tools/client (Client.exe)"]
        REPL["Client REPL"]
        ENCODE["CommandEncoder"]
        UUID["RequestIDGenerator (UUID)"]
        REPL --> ENCODE
        UUID --> ENCODE
    end

    subgraph SERVER["DistributedKV server process"]
        LISTEN["Server<br/>TCP accept loop on port 8080"]
        CONN["ClientConnection<br/>one detached thread per connection"]
        FRAMER["MessageFramer<br/>buffer and size checks"]
        DECODER["FrameDecoder<br/>binary frame to text"]
        PARSER["Parser"]
        RESULT["ParseResult"]
        ENGINE["StorageEngine"]
        EXEC["CommandExecutor"]
        DB["DataBase<br/>std::unordered_map"]
        WAL["WriteAheadLog<br/>data.wal"]

        LISTEN -->|"accepted connection"| CONN
        CONN -->|"addBytes / getNextFrame"| FRAMER
        FRAMER -->|"frame bytes"| CONN
        CONN -->|"decode(frame)"| DECODER
        DECODER -->|"command text"| CONN
        CONN -->|"parse(text)"| PARSER
        PARSER --> RESULT
        RESULT -->|"Command or error"| CONN
        CONN -->|"append / execute"| ENGINE
        ENGINE -->|"execute"| EXEC
        EXEC -->|"set / get / remove"| DB
        ENGINE -.->|"append SET and DELETE"| WAL
        WAL -.->|"replayed Commands at startup"| ENGINE
        LISTEN -.->|"replay() before accept loop"| ENGINE
    end

    ENCODE -->|"framed request over TCP"| CONN
    CONN -->|"4-byte length prefix and payload"| REPL
```

`ClientConnection` owns the per-connection framing buffer and invokes the decoder, parser, and storage engine in sequence; arrows show data and control flow, not direct calls between the intermediate stages. Solid arrows are the request path; dotted arrows are persistence and startup replay.

| Component | Source | Responsibility |
| --- | --- | --- |
| TCP listener / `Server` | [`src/server.cpp`](src/server.cpp) | Initializes Winsock, binds `INADDR_ANY:8080`, listens, accepts connections, starts WAL replay, and launches one detached thread per client. |
| `ClientConnection` | [`src/ClientConnection.cpp`](src/ClientConnection.cpp) | Receives bytes, drives framing and execution for one connection, and sends the length-prefixed response. Owns a per-connection `MessageFramer`. |
| `MessageFramer` | [`src/messageframer.cpp`](src/messageframer.cpp) | Accumulates TCP bytes in a buffer, reads the three length fields, enforces limits, and returns `WAITING`, `COMPLETE`, or `FAILED`. |
| `FrameDecoder` | [`src/FrameDecoder.cpp`](src/FrameDecoder.cpp) | Converts a complete binary frame into the text form `COMMAND key value` (empty value for GET/DELETE); maps the type byte to `SET`, `GET`, `DELETE`, or `INVALID`. |
| `Parser` / `ParseResult` | [`src/parser.cpp`](src/parser.cpp), [`include/parserresult.h`](include/parserresult.h) | Tokenizes the decoded text, validates command names and argument counts, and produces either a `Command` or an error message. |
| `Command` | [`src/command.cpp`](src/command.cpp) | Value object exposing only getters; holds command type, key, optional value, and request ID. |
| `CommandExecutor` | [`src/commandexecutor.cpp`](src/commandexecutor.cpp) | Dispatches a `Command` to the appropriate `DataBase` operation and formats the response string. It does not write to the WAL. |
| `StorageEngine` | [`src/StorageEngine.cpp`](src/StorageEngine.cpp) | Coordinates WAL appends, startup replay, and serialized execution of commands. Only SET and DELETE are forwarded to `WAL::append`. |
| `DataBase` | [`src/database.cpp`](src/database.cpp) | In-memory `std::unordered_map<std::string, std::string>` with `set`, `get`, and `remove`. |
| `WriteAheadLog` | [`src/writeaheadlog.cpp`](src/writeaheadlog.cpp) | Serializes mutating commands into a binary record format, appends and flushes them, and replays records on demand. |
| Client tool | [`tools/client/`](tools/client/) | Interactive REPL that generates a UUID request ID, encodes a frame, sends it, and reads the length-prefixed response. |

## Request Lifecycle

1. The client process initializes Winsock, creates a TCP socket, and connects to `127.0.0.1:8080`. The connection stays open for the lifetime of the REPL.
2. `Server::start()` accepts the connection and launches a detached thread that constructs a `ClientConnection`. The server itself remains in its `accept()` loop.
3. `ClientConnection::handleClient()` receives up to 4096 bytes per `recv()` call and appends them to its `MessageFramer` buffer.
4. `MessageFramer::getNextFrame()` checks whether at least 13 header bytes are present, reads the three lengths, validates them, and returns `COMPLETE` only once `13 + key + value + requestID` bytes are buffered. Otherwise it returns `WAITING` or `FAILED`.
5. `FrameDecoder::decode()` turns the frame into `COMMAND key value` text (with an empty value for GET/DELETE); the request-ID field is extracted into a local string and never used. `Parser::parse()` validates the text and returns a `ParseResult` containing a `Command` or an error message.
6. `ClientConnection` calls `StorageEngine::append(command)` first; for SET and DELETE this writes and flushes a WAL record. GET produces no WAL record.
7. `StorageEngine::execute(command)` takes `storageMutex` and calls `CommandExecutor`, which mutates or reads the `DataBase` and returns a plain-text result such as `SUCCESS` or `Key not found`.
8. The server writes a 4-byte big-endian payload length followed by the payload bytes. The client reads both and prints only the payload.

```mermaid
sequenceDiagram
    participant C as Client.exe
    participant S as ClientConnection
    participant F as MessageFramer
    participant D as FrameDecoder
    participant P as Parser
    participant E as StorageEngine
    participant W as WriteAheadLog
    participant X as CommandExecutor
    participant DB as DataBase

    C->>S: TCP connect to 127.0.0.1 port 8080
    C->>S: send framed request bytes
    S->>F: addBytes(received chunk)
    F-->>S: WAITING, COMPLETE, or FAILED
    S->>D: decode(frame)
    D-->>S: canonical command text
    S->>P: parse(command text)
    P-->>S: ParseResult with Command or error
    S->>E: append(command)
    E->>W: serialize, write, and flush SET or DELETE record
    S->>E: execute(command)
    E->>X: execute(command) under storageMutex
    X->>DB: set, get, or remove
    DB-->>X: result
    X-->>E: response string
    E-->>S: response string
    S-->>C: 4-byte big-endian length and payload
```

Two details of the current implementation are worth noting: `getNextFrame()` is called **once per `recv()`**, so if a single receive contains more than one request frame, the remaining frames stay buffered until another receive occurs; and a parse or framing failure throws, which ends the connection instead of returning an error response.

## Features

### Commands

| Command | Type byte | Behavior | Response payload |
| --- | --- | --- | --- |
| `SET <key> <value>` | `0` | Stores a key–value pair in `DataBase`; a WAL record is written before execution. | `SUCCESS` when a new pair is stored or the value changes; `FAIL` when the stored value is already identical. |
| `GET <key>` | `1` | Reads from the in-memory map; no WAL record is written. | The stored value, or `Key not found` when the key is absent. |
| `DELETE <key>` | `2` | Removes the key from `DataBase`; a WAL record is written before execution. | `SUCCESS` when a key was removed, otherwise `Key not found`. |

### Connection, framing, and identifiers

- **Persistent TCP connections.** The client connects once and loops over commands until the user enters `exit` or `EXIT`. The server keeps the socket open and processes incoming frames until the peer disconnects.
- **Request framing.** Each request starts with a 13-byte header containing a command byte and three big-endian length fields. This lets the server detect incomplete requests and reject oversized ones before treating buffered bytes as a command.
- **Request identifiers.** The supplied client generates a fresh UUID per command with `UuidCreate` and places its text in the frame's request-ID field. `FrameDecoder` extracts that field into a local string that it never uses; the server-side `Parser` constructs every `Command` with the fixed ID `"request1"`. Consequently, WAL records contain `"request1"`, and responses do not echo any request ID. End-to-end ID propagation is not implemented.

### Validation and error handling

- `MessageFramer` rejects frames whose key, value, or request-ID lengths exceed their limits. It also checks that the three lengths sum to at most 12 MiB, but that aggregate check is effectively unreachable: the three per-field maxima sum to about 11.0 MiB.
- `FrameDecoder` maps an unrecognized type byte to `INVALID`; `Parser` then rejects it as an unknown command.
- `Parser` requires exactly three tokens for `SET` and two for `GET`/`DELETE`, and returns specific messages such as `Too many keywords.`, `Too few arguments`, and `No such Command type exist.`
- Socket errors, framing failures, parse failures, and WAL write failures throw `std::runtime_error`. The per-client thread catches exceptions from its connection handler, logs them, and closes the socket. The client receives a closed connection rather than a structured error response.

### Storage behavior

- Data lives in a single `std::unordered_map` in the server process; it is not persisted as a snapshot or table file.
- Although `ClientConnection` calls `append()` for every parsed command, `StorageEngine::append()` filters to SET and DELETE before touching the WAL.
- Keys and values are byte strings at the frame level, but the server converts frames to whitespace-delimited text before parsing, so embedded spaces cannot be used in keys or values.
- `DataBase::set()` reports `false` when the requested value equals the existing value, which surfaces to clients as `FAIL` for a repeated identical `SET`.

## Storage and Persistence

### In-memory state and the WAL

`DataBase` is the authoritative read path: all `GET` operations are served from memory. Durability of mutations is attempted through `WriteAheadLog`, opened once in binary append mode at `<KV_DATA_DIR>/data.wal`. In `ClientConnection::handleClient()`, `StorageEngine::append()` is called **before** `StorageEngine::execute()`, so SET and DELETE records are written before the corresponding map change. `WriteAheadLog::append()` calls `std::ofstream::flush()` after every record.

### WAL record encoding

All length fields are unsigned 32-bit big-endian. A SET WAL record uses the same field layout and byte order as a request frame (type byte, three lengths, then key, value, and request ID). DELETE records differ, as detailed below.

**SET record** (type byte `0`; total `13 + K + V + R` bytes):

| Offset | Bytes | Field |
| --- | --- | --- |
| `0` | 1 | Command type (`0` = SET) |
| `1–4` | 4 | Key length `K` |
| `5–8` | 4 | Value length `V` |
| `9–12` | 4 | Request ID length `R` |
| `13 … 12+K` | `K` | Key bytes |
| next `V` | `V` | Value bytes |
| next `R` | `R` | Request ID bytes |

**DELETE record** (type byte `2`; total `9 + K + R` bytes):

| Offset | Bytes | Field |
| --- | --- | --- |
| `0` | 1 | Command type (`2` = DELETE) |
| `1–4` | 4 | Key length `K` |
| `5–8` | 4 | Request ID length `R` |
| `9 … 8+K` | `K` | Key bytes |
| next `R` | `R` | Request ID bytes |

`GET` has enum value `1` but is never written to the log. There is no magic number, version field, checksum, or trailing record delimiter beyond the length fields.

### Recovery

`Server::start()` calls `StorageEngine::replay()` after `listen()` and before the accept loop. `WriteAheadLog::replay()` opens the file in binary mode with `std::ios::ate`, records the file size, seeks to the beginning, and repeatedly peeks at the type byte, rewinds one byte, and deserializes a complete record. `StorageEngine::replay()` then re-executes each returned `Command` through `CommandExecutor` into the fresh in-memory map; response strings from replay are discarded.

### Incomplete or corrupted records

Replay does **not** skip or truncate malformed records. `readUint32()` and `readstring()` throw `std::runtime_error` when a read fails, and an unrecognized type byte throws `Invalid command in WAL.`. Since `Server::start()` and `main()` do not catch these exceptions, a truncated or corrupt WAL aborts startup. A private `validateRecord()` helper exists in [`src/writeaheadlog.cpp`](src/writeaheadlog.cpp), but it is never called and performs no record validation.

### What is and is not guaranteed

- **Provided:** after a clean process restart with an intact WAL, logged SET/DELETE operations are replayed into the in-memory map, so their effects survive the restart.
- **Not provided:** `std::ofstream::flush()` pushes the C++ stream buffer to the OS, but neither `fsync` nor `FlushFileBuffers` is called, so no power-loss durability guarantee is made; no checksums or corruption recovery; no multi-operation transactions or atomic commit; no snapshots or compaction, so the log grows as mutations accumulate.
- **Append/apply gap:** the WAL record is written before the in-memory change. A failure between those steps leaves a logged command that startup replay would apply even though the original client never received a result.
- **Concurrency note:** `StorageEngine::execute()` holds `storageMutex`, but `StorageEngine::append()` and the `append()` → `execute()` sequence are outside that lock. The implementation therefore does not provide a full thread-safety or serialization guarantee for the complete request path.

## Protocol Design

### Network protocol

**Request frame** — total size `13 + K + V + R` bytes:

| Offset | Bytes | Field | Encoding |
| --- | --- | --- | --- |
| `0` | 1 | Command type | Enum value as a single byte: `0` = SET, `1` = GET, `2` = DELETE |
| `1–4` | 4 | Key length `K` | Unsigned 32-bit big-endian |
| `5–8` | 4 | Value length `V` | Unsigned 32-bit big-endian; `0` for GET and DELETE |
| `9–12` | 4 | Request ID length `R` | Unsigned 32-bit big-endian |
| `13 …` | `K` | Key | Raw bytes |
| next | `V` | Value | Raw bytes; empty for GET and DELETE |
| next | `R` | Request ID | Raw bytes; UUID text from the supplied client |

**Response frame** — total size `4 + N` bytes:

| Offset | Bytes | Field | Encoding |
| --- | --- | --- | --- |
| `0–3` | 4 | Payload length `N` | Unsigned 32-bit big-endian |
| `4 …` | `N` | Payload | Raw response text from `CommandExecutor` |

The protocol has no status code, no typed error frame, and no request ID echo. Application-level outcomes such as `FAIL` and `Key not found` are returned as ordinary text payloads. The server makes two `sendAll()` calls — one for the header and one for the payload — each looping until all bytes are sent; the client consumes both and prints only the payload.

Example: `SET name krishna` with a 36-byte UUID request ID.

```text
00                      command type: SET
00 00 00 04             key length: 4
00 00 00 07             value length: 7
00 00 00 24             request ID length: 36
6e 61 6d 65             "name"
6b 72 69 73 68 6e 61    "krishna"
<36 ASCII bytes>        UUID text

Response:
00 00 00 07             payload length: 7
53 55 43 43 45 53 53    "SUCCESS"
```

The server converts the frame into `SET name krishna` text before parsing. Because `Parser` tokenizes on whitespace, keys and values must be single whitespace-free tokens; the request ID bytes are excluded from that text.

### WAL encoding

The WAL binary format is documented in [Storage and Persistence](#storage-and-persistence). A SET WAL record has the same 13-byte header layout as a request frame; a DELETE WAL record omits the value-length field, leaving a 9-byte header. The two formats are therefore not interchangeable for DELETE.

## Project Structure

```text
cpp-distributed-kv/
├── CMakeLists.txt                  # C++20 targets, include paths, ws2_32/Rpcrt4, KV_DATA_DIR
├── README.md
├── .gitignore                      # ignores build output, WAL files, and editor settings
├── .vscode/                        # local IntelliSense/compiler configuration (not tracked)
│   ├── c_cpp_properties.json
│   └── settings.json
├── include/                        # server-side public headers
│   ├── ClientConnection.h
│   ├── FrameDecoder.h
│   ├── StorageEngine.h
│   ├── command.h
│   ├── commandexecutor.h
│   ├── database.h
│   ├── messageframer.h
│   ├── parser.h
│   ├── parserresult.h
│   ├── server.h
│   └── writeaheadlog.h
├── src/                            # server implementation
│   ├── ClientConnection.cpp
│   ├── FrameDecoder.cpp
│   ├── StorageEngine.cpp
│   ├── command.cpp
│   ├── commandexecutor.cpp
│   ├── database.cpp
│   ├── main.cpp                    # entry point: creates data dir and starts Server on port 8080
│   ├── messageframer.cpp
│   ├── parser.cpp
│   ├── server.cpp
│   └── writeaheadlog.cpp
├── tools/client/                   # interactive CLI client
│   ├── Client.cpp                  # Winsock setup, REPL, response decoding
│   ├── CommandEncoder.cpp          # text command to request frame
│   ├── CommandEncoder.h
│   ├── RequestIDGenerator.cpp      # UUID request IDs via UuidCreate
│   └── RequestIDGenerator.h
├── data/                           # runtime data directory
│   ├── .gitkeep
│   └── data.wal                    # generated at runtime; ignored by Git
├── benchmarks/                     # empty placeholder directory
├── docs/                           # empty placeholder directory
├── tests/                          # empty placeholder directory
└── build/                          # generated CMake build tree; ignored by Git
```

## Build and Run

The code targets Windows and uses Winsock 2 (`winsock2.h`, `ws2tcpip.h`) and the Windows RPC UUID API (`rpc.h`). CMake links `ws2_32` for both executables and `Rpcrt4` for the client.

### Prerequisites

- Windows with [MSYS2](https://www.msys2.org/).
- Run every command below from an **MSYS2 UCRT64 shell**, not plain PowerShell or `cmd.exe`. The compiler on `PATH` must support C++20 and `<filesystem>`; an older MinGW GCC (for example `C:\MinGW\bin\g++`) fails both CMake configuration and compilation.
- GCC, CMake 3.16 or newer, and MinGW make in that environment:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make
```

No third-party C++ libraries are required.

### Clone and configure

```bash
git clone https://github.com/guruaryakrishna/cpp-distributed-kv.git
cd cpp-distributed-kv
cmake -S . -B build -G "MinGW Makefiles"
```

CMake creates the `data/` directory during configuration and passes its absolute path to the server as the `KV_DATA_DIR` compile definition.

### Build

```bash
cmake --build build
```

This produces `build/DistributedKV.exe` (server) and `build/Client.exe` (client).

### Start the server

```bash
./build/DistributedKV.exe
```

Expected startup output:

```text
DISTRIBUTED KEY-VALUE STORE STARTED
Using WAL file: <absolute path to data.wal>
Server is listening on port 8080
```

The server binds to all interfaces on TCP port 8080. Run it before starting the client.

### Connect a client

In a second UCRT64 terminal:

```bash
./build/Client.exe
```

The client connects to `127.0.0.1:8080`, shows a `KV>` prompt, and processes one command per line until `exit` or `EXIT` is entered.

### Shut down

- Client: enter `exit` or `EXIT` to close that client connection only.
- Server: press `Ctrl+C` in the server terminal. There is no shutdown command in the protocol, and closing clients does not stop the server.

### Linux and macOS

Not supported by the current code. The sources include Windows-only headers and CMake links Windows system libraries; no POSIX socket abstraction, build option, or platform guard exists in the repository. A port would require replacing Winsock and the RPC UUID generator and making the link libraries conditional.

## Usage Examples

The client prints only the response payload; it consumes the 4-byte length header itself. A complete session over one persistent connection looks like this:

```text
$ ./build/Client.exe
KV> SET name krishna
SUCCESS
KV> GET name
krishna
KV> DELETE name
SUCCESS
KV> GET name
Key not found
KV> SET name krishna
SUCCESS
KV> SET name krishna
FAIL
KV> exit
```

Explanation of the responses:

- `SET name krishna` stores the pair and returns `SUCCESS`.
- `GET name` returns the stored value verbatim.
- `DELETE name` removes the key and returns `SUCCESS`; a subsequent `GET` returns `Key not found`.
- After deletion, the same `SET` succeeds again. Repeating it without changing the value returns `FAIL` because `DataBase::set()` treats an unchanged value as a non-update.

At the wire level, each line above is turned into one request frame by `CommandEncoder`, with a new UUID in the request-ID field. A `GET` or `DELETE` frame carries a value length of `0` and no value bytes. Invalid input (unknown command, wrong token count, or more than three tokens) is rejected by `CommandEncoder` before sending; `Client.cpp` does not catch that exception, so the client process terminates. Malformed bytes received by the server cause the connection to be closed.

## Configuration and Limits

Limits enforced by `MessageFramer` before a frame is extracted:

| Limit | Value | Defined in |
| --- | --- | --- |
| Maximum key length | 1,048,576 bytes (1 MiB) | `MAX_KEY_SIZE` in [`include/messageframer.h`](include/messageframer.h) |
| Maximum value length | 10,485,760 bytes (10 MiB) | `MAX_VALUE_SIZE` in [`include/messageframer.h`](include/messageframer.h) |
| Maximum request ID length | 64 bytes | `MAX_REQUEST_ID_LENGTH` in [`include/messageframer.h`](include/messageframer.h) |
| Maximum `key + value + requestID` | 12,582,912 bytes (12 MiB) | `MAX_FRAME_SIZE` in [`include/messageframer.h`](include/messageframer.h) |

The frame-size check sums the three length fields, so the 13-byte header is additional to this value. The three per-field maxima sum to 11,534,400 bytes (about 11.0 MiB), so the 12 MiB aggregate check never rejects a frame that has already passed the per-field checks. `CommandEncoder` only checks for 32-bit field overflow; it does not enforce these limits locally, so an oversized request is rejected by the server and terminates that connection.

Other fixed configuration:

| Setting | Value | Source |
| --- | --- | --- |
| Server port | `8080` | [`src/main.cpp`](src/main.cpp), [`tools/client/Client.cpp`](tools/client/Client.cpp) |
| Server bind address | `INADDR_ANY` | [`src/server.cpp`](src/server.cpp) |
| Client target address | `127.0.0.1` | [`tools/client/Client.cpp`](tools/client/Client.cpp) |
| Receive chunk size | 4096 bytes per `recv()` | [`src/ClientConnection.cpp`](src/ClientConnection.cpp) |
| Request ID sent by client | UUID text (36 characters) | [`tools/client/RequestIDGenerator.cpp`](tools/client/RequestIDGenerator.cpp) |
| Request ID used by server | fixed `"request1"` | [`src/parser.cpp`](src/parser.cpp) |
| WAL path | `<KV_DATA_DIR>/data.wal` | [`CMakeLists.txt`](CMakeLists.txt), [`src/main.cpp`](src/main.cpp) |
| WAL write policy | `flush()` after each appended record | [`src/writeaheadlog.cpp`](src/writeaheadlog.cpp) |

## Engineering Decisions

- **TCP with persistent connections.** The REPL and connection handler both loop until the peer stops, avoiding a connect/teardown cycle per command. TCP provides ordered byte delivery; framing is added at the application layer.
- **Application-level framing.** Without explicit lengths, a stream socket cannot tell where one request ends and the next begins. The 13-byte header also gives the server a place to validate sizes before accepting a full frame.
- **Separate decode, parse, and execute stages.** `FrameDecoder` handles binary-to-text conversion, `Parser` handles syntax and validation, `ParseResult` carries success or failure without exceptions, and `CommandExecutor` handles command dispatch. Storage is reached only through `StorageEngine`, keeping Winsock code out of the database and log.
- **Write-ahead append before apply.** Mutating commands are serialized and flushed before `DataBase` is changed, and replay reuses the same `CommandExecutor` path used at runtime, keeping record production and consumption aligned.
- **A mutex around execution.** `StorageEngine::execute()` serializes access to the shared `DataBase` across per-client threads. As noted above, WAL appends are outside that lock, so this is a partial rather than complete concurrency guarantee.
- **Client-generated UUIDs.** A unique ID per request is a natural basis for correlation; the current server does not yet carry that ID beyond `FrameDecoder`, which is recorded as a limitation rather than presented as a finished feature.

## Current Limitations and Future Work

### Current limitations

- Single server process only: no replication, consensus, failover, sharding, or fault tolerance.
- No authentication, authorization, encryption, or TLS.
- Request IDs are not propagated: the server replaces them with `"request1"`, and responses carry no correlation data.
- No structured error responses; invalid frames or commands terminate the connection, and errors are only logged server-side.
- Only one frame is extracted per `recv()` call; multiple frames arriving together are not processed until another receive occurs.
- Keys and values cannot contain whitespace; empty values cannot be set through the supplied client.
- A repeated identical `SET` returns `FAIL` rather than `SUCCESS`.
- WAL appends and the append→execute sequence are not protected by `storageMutex`; no full request-level atomicity is guaranteed.
- A failure between WAL append and in-memory execution is not reconciled: replay applies the logged command even if the client never received a response.
- WAL replay aborts on truncated or corrupt records; there are no checksums, versioning, or trailing-partial-record recovery. `validateRecord()` is unused.
- WAL grows without compaction, checkpointing, or snapshots; `flush()` is not an `fsync`.
- Windows-only build; no Linux/macOS support.
- Port, bind address, and client target are hardcoded; there is no config file or command-line parsing.
- No automated tests, benchmark harness, or CI configuration; `tests/`, `benchmarks/`, and `docs/` are empty in this checkout.
- `Server::getTotalRequests()` and `Server::processRequest()` exist but are unused, and `totalRequests` is never incremented; there is no request accounting or metrics.

### Future work (not implemented)

- Preserve request IDs end-to-end and include them in responses for correlation.
- Define typed response frames with status codes and error messages, and process multiple frames per receive.
- Support binary-safe keys and values using length-delimited fields instead of whitespace tokenization.
- Add WAL versioning, checksums, safe handling of a trailing partial record, configurable flush policy, and log compaction or snapshots.
- Introduce a platform abstraction so the same protocol layer can run on POSIX sockets, enabling Linux/macOS builds.
- Add unit and integration tests for framing limits, parser validation, WAL round-trips, and replay, plus a reproducible benchmark suite.
- Only as a separate, substantially larger effort: replication via a consensus protocol, partitioning, and cluster membership. None of these exist today.

## Learning Outcomes

The codebase demonstrates concrete systems-engineering work rather than a single API:

- Winsock lifecycle management: `WSAStartup`, `socket`, `bind`, `listen`, `accept`, `send`, `recv`, and cleanup.
- Per-connection threads and a shared storage engine, including where a mutex does and does not cover a multi-step operation.
- Byte-stream framing with big-endian length fields, partial-read buffering, and resource-limit enforcement.
- Separation of binary decoding, token-based parsing with a result object, command dispatch, and in-memory storage.
- Binary serialization of commands into a WAL, append-before-apply ordering, and reconstruction of state by replay.
- Explicit exception paths for network, protocol, and persistence failures, and the operational consequences of uncaught failures during recovery.
- CMake target setup for a Windows/MinGW toolchain, including system library linkage and a compile-time data-directory definition.

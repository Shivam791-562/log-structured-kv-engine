# Log-Structured Storage & Key-Value Engine

A lightweight, crash-resilient persistent key-value storage engine implemented in standard C++17. This project focuses on storage architecture fundamentals, demonstrating how database engines handle persistence, memory-to-disk transitions, and crash recovery without relying on heavy external database frameworks or third-party libraries.

## Core Features
*   **Write-Ahead Logging (WAL):** Ensures durability by logging all mutations sequentially to disk before updating the in-memory state.
*   **Volatile MemTable:** Utilizes an internal sorted memory map for high-frequency low-latency reads.
*   **Automated SSTable Flushes:** Flushes in-memory data to permanent SSTable storage once log capacity thresholds are crossed to prevent memory bloat.
*   **Deterministic State Recovery:** Features a sequential log parser that reads records upon initialization to completely reconstruct state after an unexpected or ungraceful process termination.

## Architecture & Data Flow
1. **Write Path:** `put(key, value)` -> Writes raw data sequentially to `wal.log` -> Forces an immediate OS flush to disk -> Updates volatile `memtable`.
2. **Read Path:** `get(key)` -> Queries the high-speed in-memory map directly.
3. **Recovery Path:** On startup -> Scans `wal.log` -> Synchronizes historical mutations into memory -> Transitions to active database state.

## Getting Started

### Compilation
Compile the standalone system using any standard C++17 compiler:
```bash
g++ -std=c++17 main.cpp -o kvengine.exe
```

### Execution
Run the compiled executable to verify the write, crash simulation, and automated recovery loops:
```bash
.\kvengine.exe
```
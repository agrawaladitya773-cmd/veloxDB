# veloxDB

A Redis-like server built from scratch in C++ to learn how networking and in-memory databases work.

**Status:** early stage. The server currently echoes messages back to clients. Redis commands are not implemented yet.

## Features

- Single-threaded event loop using `poll()`
- Non-blocking sockets, so one slow client doesn't block the others
- A fixed-size ring buffer for each connection's input and output
- Handles partial reads, partial writes and multiple requests in one read
- Backpressure: processing pauses when a client's output buffer is full

## Build and run

Requires Linux or WSL, `g++` with C++17 support, and `make`.

```bash
make
./server          # terminal 1, listens on port 1234
./client          # terminal 2
```

## Protocol

Each message is a 4-byte length (little-endian) followed by the payload. The maximum payload is 4096 bytes. This is a custom protocol, so `redis-cli` doesn't work yet.

## Project structure

| File | Purpose |
|---|---|
| `server.cpp` | Event loop and connection handling |
| `client.cpp` | Test client |
| `utilities/ringbuffer.h` | Ring buffer |
| `utilities/query.h` | Client request and response |
| `utilities/dosomething.h` | Full read and write helpers |
| `utilities/die.h` | Error exit helper |

## Roadmap

- [ ] RESP protocol
- [ ] `PING`, `ECHO`, `SET`, `GET`, `DEL`
- [ ] Custom hash function and hashtable with incremental rehashing
- [ ] Key expiry (`EXPIRE`, `TTL`) using a min-heap
- [ ] AVL tree
- [ ] Sorted sets (`ZADD`, `ZRANK`, `ZRANGE`)
- [ ] Multi-dimensional vector storage
- [ ] Brute-force nearest-neighbour search (cosine and Euclidean distance)
- [ ] HNSW index for faster approximate search
- [ ] Append-only file persistence
- [ ] Tests (added alongside each feature)
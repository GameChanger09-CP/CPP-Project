# Multithreaded TCP Client-Server Synchronization

A robust, production-ready multithreaded TCP Client-Server architecture implemented in modern C++ utilizing POSIX sockets and pthreads. This system handles recursive directory synchronization, allowing a remote client to seamlessly replicate deep folder hierarchies from the server.

## Architecture & Implementation

The architecture is designed to handle multiple concurrent network synchronization requests efficiently, avoiding common pitfalls like dynamic memory leaks and race conditions.

- **Concurrency Model:** Utilizes a custom thread pool pattern. The server spawns **Communication Threads** to handle incoming client socket connections, delegating file I/O and network transmission tasks to an optimized pool of **Worker Threads**.
- **Thread Synchronization:** Concurrency safety is strictly managed using `pthread_mutex` and `pthread_cond_t`. A socket-specific mutex mapping ensures that multiple worker threads do not write to the same client socket descriptor simultaneously. Console logging is also thread-safe.
- **Memory Safety:** Strictly adheres to standard C++ containers (`std::vector`, `std::string`) avoiding unsafe Variable Length Arrays (VLAs) and manual C-string copy logic, making the program resilient against stack overflow vulnerabilities during large block transmissions.
- **Reliability:** Built on top of TCP, guaranteeing ordered and intact packet delivery across the network.

## Prerequisites & Compilation

Requires a C++14 compatible compiler (e.g., GCC 5+) and Make.

To compile the entire suite with optimizations:
```bash
make all


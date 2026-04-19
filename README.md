# 🚀 Remote Directory Synchronization Engine

A robust, high-performance multithreaded TCP Client-Server architecture built in modern C++.

This project acts as a foundational version of services like Dropbox or Google Drive. It allows a remote client to connect to a server, request a specific folder, and perfectly clone the entire folder hierarchy (including nested subfolders and files) onto the local machine.

---

## ✨ Key Features

### High-Performance Thread Pool
- Uses a fixed-size **Thread Pool** instead of creating a new thread for every file.
- Efficiently queues thousands of files.
- Prevents CPU overload and server crashes.

### Flawless Data Transfer
- Built on **TCP Protocol**.
- Guarantees ordered, reliable, and corruption-free file transfer.
- Ensures bit-for-bit accurate synchronization.

### Advanced Concurrency Control
- Uses strict POSIX synchronization:
  - `pthread_mutex`
  - `pthread_cond_t`

- Dynamically maps a unique mutex to each client socket.

- Prevents:
  - Network stream interleaving
  - Race conditions
  - Concurrent write corruption

### Recursive Folder Cloning
- Scans and transfers entire directory trees.
- Preserves:
  - Nested folders
  - File hierarchy
  - File structure

### Memory Safe
- Uses modern C++ containers:
  - `std::vector`
  - `std::string`

- Prevents:
  - Stack overflow vulnerabilities
  - Unsafe memory handling

---

## 📂 Repository Structure

```text
├── Data_Server/
│   ├── dataServer.cpp       # Main server logic and thread pool initialization
│   ├── dataServer.h         # Server configurations and global variables
│   ├── helperFunctions.cpp  # Core networking and file processing functions
│   └── helperFunctions.h    # Headers for helper functions
│
├── Remote_Client/
│   ├── remoteClient.cpp     # Client-side networking and file reconstruction logic
│   └── remoteClient.h       # Headers for the client
│
├── Makefile                 # Automated build script
└── README.md                # Project documentation
```

---

# 🛠️ How to Start the Project

## Prerequisites

Make sure you have:

- Linux / macOS (or WSL on Windows)
- `g++` (supports C++14)
- `make`

---

## 1️⃣ Build the Software

Compile the server and client:

```bash
make
```

This will generate both executable programs.

---

## 2️⃣ Start the Server (Host)

Run the server:

```bash
./Data_Server/dataServer -p 8080 -s 10 -q 100 -b 4096
```

### Flags Explained

| Flag | Meaning |
|------|---------|
| `-p 8080` | Opens port 8080 |
| `-s 10` | Creates 10 worker threads |
| `-q 100` | Task queue size of 100 |
| `-b 4096` | Transfers data in 4096-byte chunks |

---

## 3️⃣ Run the Client (Downloader)

Open a second terminal and run:

```bash
./Remote_Client/remoteClient -i 127.0.0.1 -p 8080 -d target_folder/
```

### Flags Explained

| Flag | Meaning |
|------|---------|
| `-i 127.0.0.1` | Connect to localhost |
| `-p 8080` | Connect to server port 8080 |
| `-d target_folder/` | Request this directory and clone everything inside it |

> **Note:** Make sure `target_folder/` exists on the server side.

---

## 📥 What Happens Next?

Once the client starts:

- Connects to the remote server  
- Requests the target directory  
- Recreates the folder structure locally  
- Downloads all files automatically  

Your local machine will now contain an exact cloned copy.

---

## 🧹 Cleaning Up

Remove generated binaries and object files:

```bash
make clean
```

Keeps your workspace clean for fresh builds.

---

## ⚙️ Tech Stack

- C++14  
- POSIX Threads (`pthreads`)  
- POSIX Sockets  
- Linux/Unix System APIs  
- Multithreading  
- TCP Networking  

---

## 📌 Core Concepts Used

- Client-Server Architecture  
- Thread Pool Design Pattern  
- Producer-Consumer Queue  
- Mutex & Condition Variables  
- Recursive Directory Traversal  
- TCP Socket Programming  
- Concurrent File Transfer  

---

## 🌟 Future Improvements

Possible extensions:

- File change detection (incremental sync)
- Compression before transfer
- Encryption using SSL/TLS
- Authentication support
- Resume interrupted downloads
- Cross-machine distributed synchronization

---

## 👨‍💻 Author

Built as a systems programming project focused on networking, concurrency, and scalable file synchronization in modern C++.

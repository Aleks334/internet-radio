# Internet radio

An internet radio in client-server architecture. The server broadcasts one shared queue of MP3 files to all connected clients. Every user can listen, upload files, reorder, remove or clear queued tracks, and skip the current one. Changes are visible to all users immediately.

The server is written in C++ with BSD sockets and runs on Linux. The client is written in Java with JavaFX. They communicate over a custom protocol written on TCP.

https://www.cs.put.poznan.pl/jkonczak/sk2:projekt

## Requirements

Client: 
- JDK 21

The server requires Linux, g++, CMake 3.24+ and make. On Windows, use Ubuntu in WSL. Valgrind and Cppcheck are used for code analysis.

Fedora:
```bash
sudo dnf install gcc-c++ cmake make valgrind cppcheck
```

Ubuntu 24.04 or newer, including Ubuntu in WSL:
```bash
sudo apt update
sudo apt install g++ cmake make nlohmann-json3-dev valgrind cppcheck
```

## Running the server

On Windows, open PowerShell in the repository and enter Ubuntu:
```powershell
wsl -d Ubuntu
```

From the repository root in Linux or WSL:
```bash
cmake -S server -B server/build
cmake --build server/build
./server/build/radio-server 5000
```

You can also set the maximum file size in MB (1-1024, default 50) and queue length (1-1000, default 100):
```bash
./server/build/radio-server 5000 20 10
```

## Running the client
```
cd client
./gradlew run
```

## Code analysis

After building the server, run the same checks as GitHub Actions from the repository root:
```bash
timeout --preserve-status --signal=TERM --kill-after=5s 5s \
  valgrind --leak-check=full --error-exitcode=1 ./server/build/radio-server 5000
cppcheck --enable=warning,style,performance,portability \
  --suppress=cstyleCast:server/src/server.cpp --error-exitcode=1 server/src
```

The Valgrind check sends SIGTERM after five seconds so a running server can shut down and report memory errors.

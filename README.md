# Internet radio

An internet radio in client-server architecture. The server broadcasts one shared queue of MP3 files to all connected clients. Every user can listen, upload files, reorder, remove or clear queued tracks, and skip the current one. Changes are visible to all users immediately.

The server is written in C++ with BSD sockets and runs on Linux. The client is written in Java with JavaFX. They communicate over a custom protocol written on TCP.

https://www.cs.put.poznan.pl/jkonczak/sk2:projekt

## Requirements

Client: 
- JDK 21

Server, one of:
- Docker
- Linux with g++, CMake 3.24+ and make. JSON library is downloaded by CMake. valgrind and cppcheck are only needed for code analysis.

Fedora:
```
sudo dnf install gcc-c++ cmake make valgrind cppcheck
```

Ubuntu 24.04 or newer:
```
sudo apt install g++ cmake make valgrind cppcheck
```

## Running the server

With Docker (port 5000):
```
docker compose up
```

Natively on Linux:
```
cd server
cmake -S . -B build
cmake --build build
./build/radio-server 5000
```

## Running the client
```
cd client
./gradlew run
```

## Code analysis

What each tool does:

- `valgrind` runs dynamic code analysis
- `cppcheck` performs static code analysis

### Server in Docker (on Windows):

First stop server if still runs, then open a shell in the container:
```
docker compose run --rm --service-ports server bash
```

and run inside it:
```
cmake -S /server -B /build && cmake --build /build
valgrind --leak-check=full /build/radio-server 5000
cppcheck --enable=warning,style,performance,portability /server/src
```

### Server natively on Linux:
```
cd server
cmake -S . -B build && cmake --build build
valgrind --leak-check=full ./build/radio-server 5000
cppcheck --enable=warning,style,performance,portability src
```

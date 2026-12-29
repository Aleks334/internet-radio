cmake_minimum_required(VERSION 3.24)
project(radio_server LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    FIND_PACKAGE_ARGS 3.11
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(radio-server
    src/main.cpp
    src/port.cpp
    src/track_queue.cpp
)
target_link_libraries(radio-server PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(radio-server PRIVATE -Wall -Wextra)

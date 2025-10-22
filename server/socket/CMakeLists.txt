# Minimal CMakeLists.txt for WebSocket plugin server
# Target: Linux x86_64, C++17

cmake_minimum_required(VERSION 3.15)
project(websocket_plugin_server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Server executable
add_executable(socket-server
    src/server.cpp
)

# TODO: Add WebSocket++ or Boost.Beast dependencies
# TODO: Add plugin loader and routing logic

# Install target
install(TARGETS socket-server DESTINATION bin)

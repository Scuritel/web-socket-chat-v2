# CMakeLists.txt for WebSocket plugin server
# Target: Linux x86_64, C++17

cmake_minimum_required(VERSION 3.15)
project(websocket_plugin_server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pthread")

# Server executable
add_executable(socket-server
    src/server.cpp
    src/websocket.cpp
    src/client_registry.cpp
    src/message_router.cpp
    src/crypto_utils.cpp
)

# Link pthread
target_link_libraries(socket-server pthread)

# Install target
install(TARGETS socket-server DESTINATION bin)

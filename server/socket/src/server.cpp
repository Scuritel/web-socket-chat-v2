// WebSocket Plugin Server - Main Implementation
#include "websocket.h"
#include "client_registry.h"
#include "message_router.h"
#include "message_history.h"
#include "plugin_loader.h"
#include "plugin_manager.h"
#include "kill_switch.h"
#include "logger.h"
#include <iostream>
#include <sstream>
#include <cstring>
#include <chrono>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>
#include <vector>
#include <algorithm>
#include <filesystem>

constexpr int DEFAULT_PORT = 9000;
constexpr int MAX_CLIENTS = 100;
constexpr int BUFFER_SIZE = 4096;

int main(int argc, char* argv[]) {
    int port = DEFAULT_PORT;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = std::atoi(argv[i + 1]);
            ++i;
        }
    }
    
    std::cout << "WebSocket Plugin Server starting on port " << port << std::endl;
    
    // Create socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return 1;
    }
    
    // Set socket options
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // Bind socket
    struct sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed" << std::endl;
        close(server_fd);
        return 1;
    }
    
    // Listen
    if (listen(server_fd, MAX_CLIENTS) < 0) {
        std::cerr << "Listen failed" << std::endl;
        close(server_fd);
        return 1;
    }
    
    std::cout << "Server listening on port " << port << std::endl;
    
    // Initialize client registry, message history, plugin loader, and router
    auto registry = std::make_shared<ClientRegistry>();
    auto message_history = std::make_shared<MessageHistory>(1000);  // Keep last 1000 messages
    auto plugin_loader = std::make_shared<PluginLoader>();
    MessageRouter router(registry, plugin_loader, message_history);
    
    // Initialize plugin manager and start monitoring for enable/disable changes
    std::string plugins_path = "../../plugins";
    auto plugin_manager = std::make_shared<PluginManager>(plugin_loader, plugins_path);
    
    // Register callback to broadcast plugin lifecycle events to all clients
    plugin_manager->set_event_callback(
        [&registry, &router](const std::string& plugin_id, const std::string& event,
                            const std::string& plugin_name, int cmd_count) {
            // Build broadcast message
            std::ostringstream msg;
            msg << "{\"type\":\"plugin_event\",";
            msg << "\"event\":\"" << event << "\",";
            msg << "\"plugin_id\":\"" << plugin_id << "\",";
            msg << "\"plugin_name\":\"" << plugin_name << "\",";
            msg << "\"command_count\":" << cmd_count << "}";
            
            std::string message = msg.str();
            std::cout << "Broadcasting plugin event: " << message << std::endl;
            
            // Send to all registered clients
            auto clients = registry->get_all_clients();
            for (const auto& client : clients) {
                if (client->registered) {
                    router.send_to_client(client->socket_fd, message);
                }
            }
        }
    );
    
    plugin_manager->start_monitoring();
    std::cout << "Plugin manager started (monitoring " << plugins_path << ")" << std::endl;
    
    // Initialize kill-switch monitoring
    KillSwitch::getInstance().refresh();
    std::cout << "Kill-switch initialized" << std::endl;
    
    // Poll-based event loop
    std::vector<struct pollfd> poll_fds;
    poll_fds.push_back({server_fd, POLLIN, 0});
    
    std::unordered_map<int, std::vector<uint8_t>> client_buffers;
    std::unordered_map<int, bool> handshake_done;
    
    // Time tracking for periodic tasks (kill-switch refresh)
    auto last_refresh = std::chrono::steady_clock::now();
    
    while (true) {
        // Use timeout for poll to enable periodic tasks
        int poll_count = poll(poll_fds.data(), poll_fds.size(), 2000); // 2 second timeout
        
        // Periodic kill-switch refresh (every 5 seconds)
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_refresh).count();
        if (elapsed >= 5) {
            KillSwitch::getInstance().refresh();
            last_refresh = now;
        }
        
        if (poll_count < 0) {
            std::cerr << "Poll error" << std::endl;
            break;
        }
        
        if (poll_count == 0) {
            // Timeout - continue loop for periodic tasks
            continue;
        }
        
        // Check for new connections
        if (poll_fds[0].revents & POLLIN) {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
            
            if (client_fd >= 0) {
                std::cout << "New connection: fd=" << client_fd << std::endl;
                poll_fds.push_back({client_fd, POLLIN, 0});
                handshake_done[client_fd] = false;
            }
        }
        
        // Check existing clients
        for (size_t i = 1; i < poll_fds.size(); ) {
            int fd = poll_fds[i].fd;
            
            if (poll_fds[i].revents & (POLLIN | POLLERR | POLLHUP)) {
                char buffer[BUFFER_SIZE];
                ssize_t bytes = recv(fd, buffer, sizeof(buffer), 0);
                
                if (bytes <= 0) {
                    // Connection closed
                    std::cout << "Client disconnected: fd=" << fd << std::endl;
                    registry->remove_client(fd);
                    close(fd);
                    poll_fds.erase(poll_fds.begin() + i);
                    client_buffers.erase(fd);
                    handshake_done.erase(fd);
                    continue;
                }
                
                // Handle WebSocket handshake
                if (!handshake_done[fd]) {
                    std::string request(buffer, bytes);
                    std::string response = websocket::handle_handshake(request);
                    
                    if (!response.empty()) {
                        send(fd, response.c_str(), response.length(), 0);
                        handshake_done[fd] = true;
                        std::cout << "WebSocket handshake complete: fd=" << fd << std::endl;
                    }
                } else {
                    // Parse WebSocket frames
                    auto& buf = client_buffers[fd];
                    buf.insert(buf.end(), buffer, buffer + bytes);
                    
                    size_t consumed = 0;
                    auto frame = websocket::parse_frame(buf, consumed);
                    
                    if (consumed > 0) {
                        buf.erase(buf.begin(), buf.begin() + consumed);
                        
                        if (frame.opcode == websocket::Opcode::TEXT) {
                            std::string message(frame.payload.begin(), frame.payload.end());
                            std::cout << "Received: " << message << std::endl;
                            
                            // Route message
                            std::string response = router.route_message(fd, message);
                            
                            // Send response
                            auto response_frame = websocket::create_frame(
                                websocket::Opcode::TEXT, response);
                            send(fd, response_frame.data(), response_frame.size(), 0);
                        }
                        else if (frame.opcode == websocket::Opcode::PING) {
                            // Respond to PING with PONG (keepalive)
                            std::string pong_payload(frame.payload.begin(), frame.payload.end());
                            auto pong_frame = websocket::create_frame(
                                websocket::Opcode::PONG, pong_payload);
                            send(fd, pong_frame.data(), pong_frame.size(), 0);
                        }
                        else if (frame.opcode == websocket::Opcode::CLOSE) {
                            std::cout << "Client requested close: fd=" << fd << std::endl;
                            registry->remove_client(fd);
                            close(fd);
                            poll_fds.erase(poll_fds.begin() + i);
                            client_buffers.erase(fd);
                            handshake_done.erase(fd);
                            continue;
                        }
                    }
                }
            }
            
            ++i;
        }
    }
    
    close(server_fd);
    return 0;
}

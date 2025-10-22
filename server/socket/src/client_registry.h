// Client Registry - maintains connected clients
#ifndef CLIENT_REGISTRY_H
#define CLIENT_REGISTRY_H

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <chrono>

struct ClientInfo {
    int socket_fd;
    std::string client_id;
    std::string display_name;
    std::chrono::system_clock::time_point connected_at;
    bool registered;
};

class ClientRegistry {
public:
    // Register a new client with ID
    bool register_client(int socket_fd, const std::string& client_id, 
                        const std::string& display_name = "");
    
    // Remove client from registry
    void remove_client(int socket_fd);
    
    // Get client info by socket FD
    std::shared_ptr<ClientInfo> get_client(int socket_fd);
    
    // Get client info by client ID
    std::shared_ptr<ClientInfo> get_client_by_id(const std::string& client_id);
    
    // Get all registered clients
    std::vector<std::shared_ptr<ClientInfo>> get_all_clients();
    
    // Check if client is registered
    bool is_registered(int socket_fd);

private:
    std::unordered_map<int, std::shared_ptr<ClientInfo>> clients_by_fd_;
    std::unordered_map<std::string, std::shared_ptr<ClientInfo>> clients_by_id_;
    std::mutex mutex_;
};

#endif // CLIENT_REGISTRY_H

// Client Registry Implementation
#include "client_registry.h"
#include <algorithm>

bool ClientRegistry::register_client(int socket_fd, const std::string& client_id,
                                    const std::string& display_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check if client ID already exists
    if (clients_by_id_.find(client_id) != clients_by_id_.end()) {
        return false; // Duplicate client ID
    }
    
    auto client = std::make_shared<ClientInfo>();
    client->socket_fd = socket_fd;
    client->client_id = client_id;
    client->display_name = display_name.empty() ? client_id : display_name;
    client->connected_at = std::chrono::system_clock::now();
    client->registered = true;
    
    clients_by_fd_[socket_fd] = client;
    clients_by_id_[client_id] = client;
    
    return true;
}

void ClientRegistry::remove_client(int socket_fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = clients_by_fd_.find(socket_fd);
    if (it != clients_by_fd_.end()) {
        clients_by_id_.erase(it->second->client_id);
        clients_by_fd_.erase(it);
    }
}

std::shared_ptr<ClientInfo> ClientRegistry::get_client(int socket_fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = clients_by_fd_.find(socket_fd);
    return (it != clients_by_fd_.end()) ? it->second : nullptr;
}

std::shared_ptr<ClientInfo> ClientRegistry::get_client_by_id(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = clients_by_id_.find(client_id);
    return (it != clients_by_id_.end()) ? it->second : nullptr;
}

std::vector<std::shared_ptr<ClientInfo>> ClientRegistry::get_all_clients() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::shared_ptr<ClientInfo>> clients;
    clients.reserve(clients_by_fd_.size());
    
    for (const auto& pair : clients_by_fd_) {
        clients.push_back(pair.second);
    }
    
    return clients;
}

bool ClientRegistry::is_registered(int socket_fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = clients_by_fd_.find(socket_fd);
    return it != clients_by_fd_.end() && it->second->registered;
}

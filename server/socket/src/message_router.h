// Message Router - handles broadcast and direct messages
#ifndef MESSAGE_ROUTER_H
#define MESSAGE_ROUTER_H

#include "client_registry.h"
#include "plugin_loader.h"
#include "message_history.h"
#include <string>
#include <memory>

class MessageRouter {
public:
    explicit MessageRouter(std::shared_ptr<ClientRegistry> registry,
                          std::shared_ptr<PluginLoader> plugin_loader,
                          std::shared_ptr<MessageHistory> message_history);
    
    // Route message to appropriate handler based on command
    std::string route_message(int sender_fd, const std::string& message_json);
    
    // Handle registration request
    std::string handle_registration(int socket_fd, const std::string& client_id,
                                   const std::string& display_name);
    
    // Handle broadcast message
    std::string handle_broadcast(int sender_fd, const std::string& content);
    
    // Handle direct message
    std::string handle_direct_message(int sender_fd, const std::string& target_id,
                                     const std::string& content);
    
    // Handle help/commands request
    std::string handle_help();
    
    // Handle plugin command
    std::string handle_plugin_command(int sender_fd, const std::string& plugin_id,
                                     const std::string& command,
                                     const std::string& params);
    
    // Helper to send message to specific client (public for server broadcasts)
    bool send_to_client(int socket_fd, const std::string& message);
    
    // Apply message transformations from all plugins
    std::string apply_message_transformations(const std::string& content,
                                             const std::string& sender_id,
                                             const std::string& sender_name,
                                             const std::string& type,
                                             const std::string& target_id = "");

private:
    std::shared_ptr<ClientRegistry> registry_;
    std::shared_ptr<PluginLoader> plugin_loader_;
    std::shared_ptr<MessageHistory> message_history_;
    
    // Helper to build rich context for plugins
    std::string build_plugin_context(int sender_fd, const std::string& params);
};

#endif // MESSAGE_ROUTER_H

// Message Router Implementation
#include "message_router.h"
#include "websocket.h"
#include "kill_switch.h"
#include "logger.h"
#include <sstream>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

// Simple JSON parser helpers (minimal implementation)
static std::string json_get_string(const std::string& json, const std::string& key) {
    // Look for "key": pattern to avoid matching key name in values
    std::string pattern = "\"" + key + "\":";
    size_t key_pos = json.find(pattern);
    if (key_pos == std::string::npos) return "";
    
    size_t colon = key_pos + pattern.length();
    // Skip whitespace after colon
    while (colon < json.length() && (json[colon] == ' ' || json[colon] == '\t')) {
        colon++;
    }
    
    size_t quote_start = json.find("\"", colon);
    if (quote_start == std::string::npos) return "";
    
    // Find the closing quote, handling escaped quotes
    size_t pos = quote_start + 1;
    while (pos < json.length()) {
        if (json[pos] == '\\' && pos + 1 < json.length()) {
            // Skip escaped character
            pos += 2;
        } else if (json[pos] == '"') {
            // Found unescaped closing quote
            return json.substr(quote_start + 1, pos - quote_start - 1);
        } else {
            pos++;
        }
    }
    
    return "";  // No closing quote found
}

MessageRouter::MessageRouter(std::shared_ptr<ClientRegistry> registry,
                           std::shared_ptr<PluginLoader> plugin_loader,
                           std::shared_ptr<MessageHistory> message_history)
    : registry_(registry), plugin_loader_(plugin_loader), message_history_(message_history) {}

std::string MessageRouter::route_message(int sender_fd, const std::string& message_json) {
    // Parse command from JSON
    std::string command = json_get_string(message_json, "command");
    
    if (command == "register") {
        std::string client_id = json_get_string(message_json, "client_id");
        std::string display_name = json_get_string(message_json, "display_name");
        return handle_registration(sender_fd, client_id, display_name);
    } 
    else if (command == "broadcast") {
        std::string content = json_get_string(message_json, "message");
        return handle_broadcast(sender_fd, content);
    }
    else if (command == "direct_message") {
        std::string target_id = json_get_string(message_json, "target_id");
        std::string content = json_get_string(message_json, "message");
        return handle_direct_message(sender_fd, target_id, content);
    }
    else if (command == "help") {
        return handle_help();
    }
    else if (command == "plugin_command") {
        std::string plugin_id = json_get_string(message_json, "plugin_id");
        std::string plugin_cmd = json_get_string(message_json, "plugin_command");
        std::string params = json_get_string(message_json, "params");
        return handle_plugin_command(sender_fd, plugin_id, plugin_cmd, params);
    }
    
    // Unknown command
    std::ostringstream response;
    response << "{\"status\":\"error\",\"error\":\"Unknown command: " << command << "\"}";
    return response.str();
}

std::string MessageRouter::handle_registration(int socket_fd, const std::string& client_id,
                                              const std::string& display_name) {
    if (client_id.empty()) {
        return "{\"status\":\"error\",\"error\":\"client_id required\"}";
    }
    
    bool success = registry_->register_client(socket_fd, client_id, display_name);
    
    if (success) {
        std::ostringstream response;
        response << "{\"status\":\"ok\",\"command\":\"register\","
                << "\"client_id\":\"" << client_id << "\","
                << "\"message\":\"Registration successful\"}";
        return response.str();
    } else {
        return "{\"status\":\"error\",\"error\":\"Client ID already registered\"}";
    }
}

std::string MessageRouter::handle_broadcast(int sender_fd, const std::string& content) {
    auto sender = registry_->get_client(sender_fd);
    if (!sender || !sender->registered) {
        return "{\"status\":\"error\",\"error\":\"Not registered\"}";
    }
    
    // Record message in history
    if (message_history_) {
        message_history_->add_message(sender->client_id, sender->display_name, content, "broadcast");
    }
    
    // Create broadcast message
    std::ostringstream broadcast_msg;
    broadcast_msg << "{\"type\":\"broadcast\","
                 << "\"from\":\"" << sender->display_name << "\","
                 << "\"message\":\"" << content << "\"}";
    
    std::string msg_str = broadcast_msg.str();
    int sent_count = 0;
    
    // Send to all registered clients
    auto clients = registry_->get_all_clients();
    for (const auto& client : clients) {
        if (send_to_client(client->socket_fd, msg_str)) {
            ++sent_count;
        }
    }
    
    // Send acknowledgement to sender
    std::ostringstream ack;
    ack << "{\"status\":\"ok\",\"command\":\"broadcast\","
        << "\"recipients\":" << sent_count << "}";
    return ack.str();
}

std::string MessageRouter::handle_direct_message(int sender_fd, const std::string& target_id,
                                                const std::string& content) {
    auto sender = registry_->get_client(sender_fd);
    if (!sender || !sender->registered) {
        return "{\"status\":\"error\",\"error\":\"Not registered\"}";
    }
    
    auto target = registry_->get_client_by_id(target_id);
    if (!target) {
        return "{\"status\":\"error\",\"error\":\"Target client not found\"}";
    }
    
    // Record message in history
    if (message_history_) {
        message_history_->add_message(sender->client_id, sender->display_name, content, "direct", target_id);
    }
    
    // Create direct message
    std::ostringstream dm;
    dm << "{\"type\":\"direct_message\","
       << "\"from\":\"" << sender->display_name << "\","
       << "\"message\":\"" << content << "\"}";
    
    if (send_to_client(target->socket_fd, dm.str())) {
        return "{\"status\":\"ok\",\"command\":\"direct_message\"}";
    } else {
        return "{\"status\":\"error\",\"error\":\"Failed to send message\"}";
    }
}

std::string MessageRouter::handle_help() {
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"core_commands\":[";
    response << "{\"name\":\"register\",\"description\":\"Register with the server\"},";
    response << "{\"name\":\"broadcast\",\"description\":\"Send message to all users\"},";
    response << "{\"name\":\"direct_message\",\"description\":\"Send private message\"},";
    response << "{\"name\":\"help\",\"description\":\"Show all available commands\"}";
    response << "],";
    
    // Add plugin commands
    response << "\"plugins\":[";
    
    if (plugin_loader_) {
        auto plugin_ids = plugin_loader_->get_all_plugin_ids();
        bool first_plugin = true;
        
        for (const auto& plugin_id : plugin_ids) {
            auto plugin = plugin_loader_->get_plugin(plugin_id);
            if (!plugin) continue;
            
            if (!first_plugin) response << ",";
            
            response << "{\"id\":\"" << plugin_id << "\",";
            response << "\"name\":\"" << plugin->name << "\",";
            response << "\"commands\":[";
            
            bool first_cmd = true;
            for (const auto& cmd_pair : plugin->commands) {
                if (!first_cmd) response << ",";
                
                response << "{\"name\":\"" << cmd_pair.first << "\",";
                
                // Find command description from manifest
                std::string desc = "";
                for (const auto& manifest_cmd : plugin->manifest_commands) {
                    if (manifest_cmd.name == cmd_pair.first) {
                        desc = manifest_cmd.description;
                        break;
                    }
                }
                
                response << "\"description\":\"" << desc << "\"}";
                first_cmd = false;
            }
            
            response << "]}";
            first_plugin = false;
        }
    }
    
    response << "]}";
    return response.str();
}

std::string MessageRouter::handle_plugin_command(int sender_fd, const std::string& plugin_id,
                                                const std::string& command,
                                                const std::string& params) {
    // Check kill-switch first
    if (KillSwitch::getInstance().is_disabled()) {
        Logger::getInstance().logWarning("PLUGIN_COMMAND", 
            "Plugin command blocked by kill-switch");
        return "{\"status\":\"error\",\"error\":\"Plugin system is currently disabled\"}";
    }
    
    // Verify sender is registered
    auto sender = registry_->get_client(sender_fd);
    if (!sender) {
        return "{\"status\":\"error\",\"error\":\"Not registered\"}";
    }
    
    // Check if plugin is loaded
    if (!plugin_loader_->is_loaded(plugin_id)) {
        std::ostringstream error;
        error << "{\"status\":\"error\",\"error\":\"Plugin not loaded: " << plugin_id << "\"}";
        return error.str();
    }
    
    // Build rich context for plugin
    std::string context = build_plugin_context(sender_fd, params);
    
    // Execute plugin command with timeout wrapper
    try {
        std::string result = plugin_loader_->execute_command(plugin_id, command, context);
        return result;
    } catch (const std::exception& e) {
        std::ostringstream error;
        error << "{\"status\":\"error\",\"error\":\"Plugin execution failed: " 
              << e.what() << "\"}";
        return error.str();
    }
}

std::string MessageRouter::build_plugin_context(int sender_fd, const std::string& params) {
    std::ostringstream context;
    context << "{";
    
    // Add sender information
    auto sender = registry_->get_client(sender_fd);
    if (sender && sender->registered) {
        context << "\"sender\":{";
        context << "\"client_id\":\"" << sender->client_id << "\",";
        context << "\"display_name\":\"" << sender->display_name << "\",";
        context << "\"socket_fd\":" << sender->socket_fd;
        context << "},";
    } else {
        context << "\"sender\":null,";
    }
    
    // Add connected users list
    context << "\"users\":[";
    auto clients = registry_->get_all_clients();
    bool first_user = true;
    for (const auto& client : clients) {
        if (client->registered) {
            if (!first_user) context << ",";
            context << "{";
            context << "\"client_id\":\"" << client->client_id << "\",";
            context << "\"display_name\":\"" << client->display_name << "\"";
            context << "}";
            first_user = false;
        }
    }
    context << "],";
    
    // Add message history (last 100 messages)
    context << "\"message_history\":[";
    if (message_history_) {
        auto history = message_history_->get_last_messages(100);
        bool first_msg = true;
        for (const auto& msg : history) {
            if (!first_msg) context << ",";
            context << "{";
            context << "\"message_id\":\"" << msg.message_id << "\",";
            context << "\"sender_id\":\"" << msg.sender_id << "\",";
            context << "\"sender_name\":\"" << msg.sender_name << "\",";
            context << "\"content\":\"" << msg.content << "\",";
            context << "\"type\":\"" << msg.type << "\"";
            if (!msg.target_id.empty()) {
                context << ",\"target_id\":\"" << msg.target_id << "\"";
            }
            context << "}";
            first_msg = false;
        }
    }
    context << "],";
    
    // Add server statistics
    // Count only registered users for consistency
    int registered_count = 0;
    for (const auto& client : clients) {
        if (client->registered) {
            registered_count++;
        }
    }
    context << "\"server_stats\":{";
    context << "\"connected_users\":" << registered_count;
    if (message_history_) {
        context << ",\"total_messages\":" << message_history_->get_total_count();
        context << ",\"broadcast_messages\":" << message_history_->get_broadcast_count();
        context << ",\"private_messages\":" << message_history_->get_private_count();
    }
    context << "},";
    
    // Add original params
    context << "\"params\":" << params;
    
    context << "}";
    
    return context.str();
}

bool MessageRouter::send_to_client(int socket_fd, const std::string& message) {
    auto frame = websocket::create_frame(websocket::Opcode::TEXT, message);
    ssize_t sent = send(socket_fd, frame.data(), frame.size(), 0);
    return sent == static_cast<ssize_t>(frame.size());
}

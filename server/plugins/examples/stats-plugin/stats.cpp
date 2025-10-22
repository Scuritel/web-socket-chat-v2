// Statistics Plugin - Demonstrates using rich context
#include <string>
#include <sstream>
#include <cstring>
#include <vector>

// Platform-specific symbol export
#ifdef _WIN32
    #define PLUGIN_API __declspec(dllexport)
#else
    #define PLUGIN_API __attribute__((visibility("default")))
#endif

// Helper to unescape JSON strings
std::string unescape_json(const std::string& str) {
    std::string result;
    result.reserve(str.size());
    
    for (size_t i = 0; i < str.size(); ++i) {
        if (str[i] == '\\' && i + 1 < str.size()) {
            char next = str[i + 1];
            if (next == '"' || next == '\\' || next == '/') {
                result += next;
                ++i;
            } else if (next == 'n') {
                result += '\n';
                ++i;
            } else if (next == 't') {
                result += '\t';
                ++i;
            } else {
                result += str[i];
            }
        } else {
            result += str[i];
        }
    }
    
    return result;
}

// Helper to extract string value from JSON
std::string extract_string(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":\"";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return "";
    }
    
    start += pattern.length();
    size_t end = start;
    
    // Find closing quote, handling escaped quotes
    while (end < json.length()) {
        if (json[end] == '"' && (end == 0 || json[end-1] != '\\')) {
            break;
        }
        ++end;
    }
    
    if (end >= json.length()) {
        return "";
    }
    
    std::string value = json.substr(start, end - start);
    return unescape_json(value);
}

// Helper to extract number value from JSON
int extract_number(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return 0;
    }
    
    start += pattern.length();
    
    // Skip whitespace
    while (start < json.length() && (json[start] == ' ' || json[start] == '\t')) {
        ++start;
    }
    
    // Extract number
    size_t end = start;
    while (end < json.length() && (std::isdigit(json[end]) || json[end] == '-')) {
        ++end;
    }
    
    if (end > start) {
        return std::stoi(json.substr(start, end - start));
    }
    
    return 0;
}

// Count objects in a JSON array
int count_array_items(const std::string& json, const std::string& array_key) {
    std::string pattern = "\"" + array_key + "\":[";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return 0;
    }
    
    start += pattern.length();
    
    // Special case: empty array "[]"
    size_t first_non_space = start;
    while (first_non_space < json.length() && 
           (json[first_non_space] == ' ' || json[first_non_space] == '\n')) {
        first_non_space++;
    }
    if (first_non_space < json.length() && json[first_non_space] == ']') {
        return 0; // Empty array
    }
    
    // Count commas at depth 1 (inside the array, not in nested objects/arrays)
    int count = 0;
    int depth = 0; // Start at 0, we're at the first character after '['
    
    for (size_t i = start; i < json.length(); ++i) {
        char c = json[i];
        
        if (c == '{' || c == '[') {
            depth++;
        } else if (c == '}' || c == ']') {
            depth--;
            if (depth < 0) {
                // We've closed the main array, stop counting
                break;
            }
        } else if (c == ',' && depth == 0) {
            // Comma at the top level of the array
            count++;
        }
    }
    
    // Number of items = number of commas + 1
    return count + 1;
}

// Command: Get server statistics
extern "C" PLUGIN_API std::string cmd_stats(const std::string& context) {
    // Extract server stats from context
    int connected_users = extract_number(context, "connected_users");
    int total_messages = extract_number(context, "total_messages");
    int broadcast_messages = extract_number(context, "broadcast_messages");
    int private_messages = extract_number(context, "private_messages");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"📊 Server Stats: {users} user{user_plural} | {total} message{msg_plural} ({broadcast} broadcast, {private} private)\",";
    response << "\"data\":{";
    response << "\"users\":" << connected_users << ",";
    response << "\"user_plural\":\"" << (connected_users == 1 ? "" : "s") << "\",";
    response << "\"total\":" << total_messages << ",";
    response << "\"msg_plural\":\"" << (total_messages == 1 ? "" : "s") << "\",";
    response << "\"broadcast\":" << broadcast_messages << ",";
    response << "\"private\":" << private_messages;
    response << "}}";
    return response.str();
}


// Command: Get user count
extern "C" PLUGIN_API std::string cmd_user_count(const std::string& context) {
    int user_count = count_array_items(context, "users");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{count} user{plural} connected\",";
    response << "\"data\":{";
    response << "\"count\":" << user_count << ",";
    response << "\"plural\":\"" << (user_count == 1 ? "" : "s") << "\"";
    response << "}}";
    return response.str();
}

// Command: Get last message
extern "C" PLUGIN_API std::string cmd_last_message(const std::string& context) {
    // Extract message_history array and get last message
    std::string pattern = "\"message_history\":[";
    size_t array_start = context.find(pattern);
    
    if (array_start == std::string::npos) {
        return "{\"status\":\"ok\",\"message\":\"No messages yet\"}";
    }
    
    // Find last message in array (last object before ])
    size_t array_end = context.find("]", array_start);
    if (array_end == std::string::npos) {
        return "{\"status\":\"ok\",\"message\":\"No messages yet\"}";
    }
    
    // Work backwards to find last complete message object
    std::string array_content = context.substr(array_start + pattern.length(), 
                                               array_end - (array_start + pattern.length()));
    
    // If empty array
    if (array_content.find("{") == std::string::npos) {
        return "{\"status\":\"ok\",\"message\":\"No messages yet\"}";
    }
    
    // Extract content from last message
    size_t last_content_key = array_content.rfind("\"content\":\"");
    if (last_content_key != std::string::npos) {
        size_t content_start = last_content_key + 11;  // Length of "content":"
        size_t content_end = array_content.find("\"", content_start);
        
        if (content_end != std::string::npos) {
            std::string content = array_content.substr(content_start, content_end - content_start);
            content = unescape_json(content);
            
            std::ostringstream response;
            response << "{\"status\":\"ok\",\"message\":\"" << content << "\"}";
            return response.str();
        }
    }
    
    return "{\"status\":\"ok\",\"message\":\"Could not parse last message\"}";
}

// Command: Get user info (about the sender)
extern "C" PLUGIN_API std::string cmd_user_info(const std::string& context) {
    // Extract sender info
    std::string client_id = extract_string(context, "client_id");
    std::string display_name = extract_string(context, "display_name");
    
    if (client_id.empty()) {
        return "{\"status\":\"error\",\"error\":\"No sender information\"}";
    }
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"👤 You are: {display_name} (ID: {client_id})\",";
    response << "\"data\":{";
    response << "\"display_name\":\"" << display_name << "\",";
    response << "\"client_id\":\"" << client_id << "\"";
    response << "}}";
    return response.str();
}

// Command: Get message count
extern "C" PLUGIN_API std::string cmd_message_count(const std::string& context) {
    int total_messages = extract_number(context, "total_messages");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{count} message{plural} sent\",";
    response << "\"data\":{";
    response << "\"count\":" << total_messages << ",";
    response << "\"plural\":\"" << (total_messages == 1 ? "" : "s") << "\"";
    response << "}}";
    return response.str();
}

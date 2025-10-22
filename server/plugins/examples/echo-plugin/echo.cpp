// Echo Plugin - Example plugin implementation
#include <string>
#include <sstream>

extern "C" {

// Echo command - returns the input message
std::string cmd_echo(const std::string& context) {
    std::ostringstream response;
    response << "{\"status\":\"success\",\"echo\":" << context << "}";
    return response.str();
}

// Uppercase command - converts message to uppercase
std::string cmd_uppercase(const std::string& context) {
    // Simple JSON parsing to extract "message" field
    std::string message;
    
    size_t msg_pos = context.find("\"message\"");
    if (msg_pos != std::string::npos) {
        size_t colon = context.find(":", msg_pos);
        size_t quote1 = context.find("\"", colon);
        size_t quote2 = context.find("\"", quote1 + 1);
        
        if (quote1 != std::string::npos && quote2 != std::string::npos) {
            message = context.substr(quote1 + 1, quote2 - quote1 - 1);
        }
    }
    
    // Convert to uppercase
    for (char& c : message) {
        c = toupper(c);
    }
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":\"" << message << "\"}";
    return response.str();
}

// Reverse command - reverses the message
std::string cmd_reverse(const std::string& context) {
    // Simple JSON parsing to extract "message" field
    std::string message;
    
    size_t msg_pos = context.find("\"message\"");
    if (msg_pos != std::string::npos) {
        size_t colon = context.find(":", msg_pos);
        size_t quote1 = context.find("\"", colon);
        size_t quote2 = context.find("\"", quote1 + 1);
        
        if (quote1 != std::string::npos && quote2 != std::string::npos) {
            message = context.substr(quote1 + 1, quote2 - quote1 - 1);
        }
    }
    
    // Reverse the string
    std::string reversed(message.rbegin(), message.rend());
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":\"" << reversed << "\"}";
    return response.str();
}

} // extern "C"

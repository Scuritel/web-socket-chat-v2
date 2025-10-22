// Echo Plugin - Example plugin implementation
#include <string>
#include <sstream>
#include <algorithm>

extern "C" {

// Helper function to extract string field from JSON context
std::string extract_string(const std::string& context, const std::string& field) {
    size_t field_pos = context.find("\"" + field + "\"");
    if (field_pos != std::string::npos) {
        size_t colon = context.find(":", field_pos);
        size_t quote1 = context.find("\"", colon);
        size_t quote2 = context.find("\"", quote1 + 1);
        
        if (quote1 != std::string::npos && quote2 != std::string::npos) {
            return context.substr(quote1 + 1, quote2 - quote1 - 1);
        }
    }
    return "";
}

// Echo command - returns the input message
std::string cmd_echo(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"message\":\"" << message << "\"}";
    return response.str();
}

// Uppercase command - converts message to uppercase
std::string cmd_uppercase(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    // Convert to uppercase
    std::transform(message.begin(), message.end(), message.begin(),
                   [](unsigned char c){ return std::toupper(c); });
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":\"" << message << "\"}";
    return response.str();
}

// Reverse command - reverses the message
std::string cmd_reverse(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    // Reverse the string
    std::string reversed(message.rbegin(), message.rend());
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":\"" << reversed << "\"}";
    return response.str();
}

} // extern "C"


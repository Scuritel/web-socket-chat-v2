// Echo Plugin - Example plugin implementation
#include <string>
#include <sstream>
#include <algorithm>
#include <iostream>

// Export symbols for plugin loader
// Note: Cygwin uses GCC visibility attributes, not Windows DLL exports
#if defined(_WIN32) && !defined(__CYGWIN__)
    #define PLUGIN_API __declspec(dllexport)
#else
    #define PLUGIN_API __attribute__((visibility("default")))
#endif

extern "C" {

// Helper function to unescape a JSON string
std::string unescape_json(const std::string& str) {
    std::string result;
    result.reserve(str.length());
    
    for (size_t i = 0; i < str.length(); i++) {
        if (str[i] == '\\' && i + 1 < str.length()) {
            char next = str[i + 1];
            switch (next) {
                case '"':  result += '"'; i++; break;
                case '\\': result += '\\'; i++; break;
                case '/':  result += '/'; i++; break;
                case 'b':  result += '\b'; i++; break;
                case 'f':  result += '\f'; i++; break;
                case 'n':  result += '\n'; i++; break;
                case 'r':  result += '\r'; i++; break;
                case 't':  result += '\t'; i++; break;
                default:   result += str[i]; break;
            }
        } else {
            result += str[i];
        }
    }
    
    return result;
}

// Helper function to extract string field from JSON context
std::string extract_string(const std::string& context, const std::string& field) {
    // First unescape the JSON if it contains escaped quotes
    std::string json = unescape_json(context);
    
    // Look for "field": pattern
    std::string pattern = "\"" + field + "\":";
    size_t field_pos = json.find(pattern);
    
    if (field_pos != std::string::npos) {
        size_t colon = field_pos + pattern.length();
        
        // Skip whitespace
        while (colon < json.length() && 
               (json[colon] == ' ' || json[colon] == '\t')) {
            colon++;
        }
        
        // Find opening quote
        if (colon < json.length() && json[colon] == '"') {
            size_t quote_start = colon;
            size_t quote_end = json.find("\"", quote_start + 1);
            
            if (quote_end != std::string::npos) {
                return json.substr(quote_start + 1, quote_end - quote_start - 1);
            }
        }
    }
    return "";
}

// Echo command - returns the input message
PLUGIN_API std::string cmd_echo(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{message}\",";
    response << "\"data\":{";
    response << "\"message\":\"" << message << "\"";
    response << "}}";
    return response.str();
}

// Uppercase command - converts message to uppercase
PLUGIN_API std::string cmd_uppercase(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    // Convert to uppercase
    std::transform(message.begin(), message.end(), message.begin(),
                   [](unsigned char c){ return std::toupper(c); });
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{result}\",";
    response << "\"data\":{";
    response << "\"result\":\"" << message << "\"";
    response << "}}";
    return response.str();
}

// Reverse command - reverses the message
PLUGIN_API std::string cmd_reverse(const std::string& context) {
    std::string message = extract_string(context, "message");
    
    // Reverse the string
    std::string reversed(message.rbegin(), message.rend());
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{result}\",";
    response << "\"data\":{";
    response << "\"result\":\"" << reversed << "\"";
    response << "}}";
    return response.str();
}

} // extern "C"


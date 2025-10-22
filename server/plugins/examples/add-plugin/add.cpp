// Add Plugin - Example plugin implementation with arithmetic operations
#include <string>
#include <sstream>
#include <cstdlib>
#include <iostream>

// Export symbols for plugin loader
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

// Helper function to extract number from JSON context
double extract_number(const std::string& context, const std::string& field) {
    // First unescape the JSON if it contains escaped quotes
    std::string json = unescape_json(context);
    
    // Look for "field": pattern
    std::string pattern = "\"" + field + "\":";
    size_t field_pos = json.find(pattern);
    
    if (field_pos != std::string::npos) {
        size_t colon = field_pos + pattern.length();
        
        // Skip whitespace after colon
        while (colon < json.length() && (json[colon] == ' ' || json[colon] == '\t')) {
            colon++;
        }
        
        // Extract number (find end by comma, } or whitespace)
        size_t start = colon;
        size_t end = start;
        while (end < json.length() && 
               json[end] != ',' && 
               json[end] != '}' && 
               json[end] != ' ' &&
               json[end] != '\n') {
            end++;
        }
        
        std::string num_str = json.substr(start, end - start);
        return std::atof(num_str.c_str());
    }
    return 0.0;
}

// Add command - adds two numbers
// Supports both {"a": 5, "b": 3} and {"message": "5 3"} formats
PLUGIN_API std::string cmd_add(const std::string& context) {
    double a = 0.0, b = 0.0;
    
    // Try to extract from "a" and "b" fields first
    a = extract_number(context, "a");
    b = extract_number(context, "b");
    
    // If both are zero, try parsing from "message" field
    if (a == 0.0 && b == 0.0) {
        std::string message = extract_string(context, "message");
        if (!message.empty()) {
            // Parse two numbers from the message string
            std::istringstream iss(message);
            iss >> a >> b;
        }
    }
    
    double result = a + b;
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{result}\",";
    response << "\"data\":{";
    response << "\"result\":" << result;
    response << "}}";
    return response.str();
}

// Multiply command - multiplies two numbers
// Supports both {"a": 5, "b": 3} and {"message": "5 3"} formats
PLUGIN_API std::string cmd_multiply(const std::string& context) {
    double a = 0.0, b = 0.0;
    
    // Try to extract from "a" and "b" fields first
    a = extract_number(context, "a");
    b = extract_number(context, "b");
    
    // If both are zero, try parsing from "message" field
    if (a == 0.0 && b == 0.0) {
        std::string message = extract_string(context, "message");
        if (!message.empty()) {
            // Parse two numbers from the message string
            std::istringstream iss(message);
            iss >> a >> b;
        }
    }
    
    double result = a * b;
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{result}\",";
    response << "\"data\":{";
    response << "\"result\":" << result;
    response << "}}";
    return response.str();
}

} // extern "C"

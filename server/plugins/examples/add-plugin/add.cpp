// Add Plugin - Example plugin implementation with arithmetic operations
#include <string>
#include <sstream>
#include <cstdlib>

extern "C" {

// Helper function to extract number from JSON context
double extract_number(const std::string& context, const std::string& field) {
    size_t field_pos = context.find("\"" + field + "\"");
    if (field_pos != std::string::npos) {
        size_t colon = context.find(":", field_pos);
        if (colon != std::string::npos) {
            // Skip whitespace after colon
            size_t start = colon + 1;
            while (start < context.length() && (context[start] == ' ' || context[start] == '\t')) {
                start++;
            }
            
            // Extract number (find end by comma, } or whitespace)
            size_t end = start;
            while (end < context.length() && 
                   context[end] != ',' && 
                   context[end] != '}' && 
                   context[end] != ' ' &&
                   context[end] != '\n') {
                end++;
            }
            
            std::string num_str = context.substr(start, end - start);
            return std::atof(num_str.c_str());
        }
    }
    return 0.0;
}

// Add command - adds two numbers
std::string cmd_add(const std::string& context) {
    double a = extract_number(context, "a");
    double b = extract_number(context, "b");
    double result = a + b;
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":" << result << "}";
    return response.str();
}

// Multiply command - multiplies two numbers
std::string cmd_multiply(const std::string& context) {
    double a = extract_number(context, "a");
    double b = extract_number(context, "b");
    double result = a * b;
    
    std::ostringstream response;
    response << "{\"status\":\"success\",\"result\":" << result << "}";
    return response.str();
}

} // extern "C"

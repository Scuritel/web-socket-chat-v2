// Uppercase Transformation Plugin
// Demonstrates message transformation hooks with enable/disable commands
#include <string>
#include <algorithm>
#include <cctype>
#include <cstring>

// Platform-specific symbol export
#ifdef _WIN32
    #define PLUGIN_API __declspec(dllexport)
#else
    #define PLUGIN_API __attribute__((visibility("default")))
#endif

// Global state: whether transformation is enabled (disabled by default)
static bool transformation_enabled = false;

// Helper to extract string value from JSON
static std::string extract_string(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":\"";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return "";
    }
    
    start += pattern.length();
    size_t end = json.find("\"", start);
    
    while (end != std::string::npos && end > 0 && json[end - 1] == '\\') {
        end = json.find("\"", end + 1);
    }
    
    if (end == std::string::npos) {
        return "";
    }
    
    return json.substr(start, end - start);
}

// Helper to escape JSON strings
static std::string escape_json(const std::string& str) {
    std::string result;
    result.reserve(str.size() * 2);
    
    for (char c : str) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                    result += buf;
                } else {
                    result += c;
                }
        }
    }
    
    return result;
}

// Message transformation hook
// This function is called by the server for every message
extern "C" PLUGIN_API const char* transform_message(const char* context_json) {
    // Check if transformation is enabled
    if (!transformation_enabled) {
        // Pass through unchanged
        return nullptr;
    }
    
    // Parse context
    std::string ctx(context_json);
    std::string content = extract_string(ctx, "content");
    
    if (content.empty()) {
        // Pass through if no content
        return nullptr;
    }
    
    // Transform to uppercase
    std::string transformed = content;
    std::transform(transformed.begin(), transformed.end(), transformed.begin(), 
                  [](unsigned char c) { return std::toupper(c); });
    
    // Build result JSON (static buffer, valid until next call)
    static std::string result;
    result = "{\"action\":\"transform\",\"content\":\"" + escape_json(transformed) + "\"}";
    
    return result.c_str();
}

// Command: uppercase enable
extern "C" PLUGIN_API std::string cmd_uppercase_enable(const std::string& context) {
    transformation_enabled = true;
    return "{\"status\":\"ok\",\"template\":\"Uppercase transformation {status}\",\"data\":{\"status\":\"enabled\"}}";
}

// Command: uppercase disable
extern "C" PLUGIN_API std::string cmd_uppercase_disable(const std::string& context) {
    transformation_enabled = false;
    return "{\"status\":\"ok\",\"template\":\"Uppercase transformation {status}\",\"data\":{\"status\":\"disabled\"}}";
}

// Command: uppercase status
extern "C" PLUGIN_API std::string cmd_uppercase_status(const std::string& context) {
    if (transformation_enabled) {
        return "{\"status\":\"ok\",\"template\":\"Uppercase transformation is {state}\",\"data\":{\"state\":\"enabled\",\"enabled\":true}}";
    } else {
        return "{\"status\":\"ok\",\"template\":\"Uppercase transformation is {state}\",\"data\":{\"state\":\"disabled\",\"enabled\":false}}";
    }
}

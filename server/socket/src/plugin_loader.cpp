// Plugin Loader Implementation
#include "plugin_loader.h"
#include "logger.h"
#include <dlfcn.h>
#include <fstream>
#include <sstream>
#include <iostream>

PluginLoader::PluginLoader() {}

PluginLoader::~PluginLoader() {
    // Unload all plugins
    for (const auto& pair : plugins_) {
        if (pair.second->handle) {
            dlclose(pair.second->handle);
        }
    }
}

bool PluginLoader::load_manifest(const std::string& manifest_path,
                                 std::vector<std::string>& commands) {
    std::ifstream file(manifest_path);
    if (!file.is_open()) {
        std::cerr << "Failed to open manifest: " << manifest_path << std::endl;
        return false;
    }
    
    // Simple JSON parsing to extract command names
    std::string content((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
    
    // Look for "commands" array
    size_t commands_pos = content.find("\"commands\"");
    if (commands_pos == std::string::npos) {
        std::cerr << "No commands array in manifest" << std::endl;
        return false;
    }
    
    // Extract command names (simple parsing)
    size_t bracket = content.find("[", commands_pos);
    if (bracket == std::string::npos) {
        return false;
    }
    
    // Find the matching closing bracket for the commands array
    // Need to count nested brackets
    size_t end_bracket = bracket + 1;
    int bracket_count = 1;
    while (end_bracket < content.length() && bracket_count > 0) {
        if (content[end_bracket] == '[') {
            bracket_count++;
        } else if (content[end_bracket] == ']') {
            bracket_count--;
        }
        if (bracket_count > 0) {
            end_bracket++;
        }
    }
    
    if (bracket_count != 0) {
        std::cerr << "Mismatched brackets in commands array" << std::endl;
        return false;
    }
    
    std::string commands_section = content.substr(bracket + 1, end_bracket - bracket - 1);
    
    // Parse each command object for "name" field
    // Use "name": pattern to avoid matching "plugin_name", "command_name", etc.
    size_t pos = 0;
    while ((pos = commands_section.find("\"name\":", pos)) != std::string::npos) {
        size_t colon = pos + 7;  // Position after "name":
        // Skip whitespace
        while (colon < commands_section.length() && 
               (commands_section[colon] == ' ' || commands_section[colon] == '\t')) {
            colon++;
        }
        size_t quote1 = commands_section.find("\"", colon);
        size_t quote2 = commands_section.find("\"", quote1 + 1);
        
        if (quote1 != std::string::npos && quote2 != std::string::npos) {
            std::string cmd_name = commands_section.substr(quote1 + 1, quote2 - quote1 - 1);
            commands.push_back(cmd_name);
            pos = quote2 + 1;
        } else {
            break;
        }
    }
    
    return !commands.empty();
}

bool PluginLoader::load_plugin(const std::string& plugin_id,
                               const std::string& plugin_path,
                               const std::string& manifest_path) {
    // Check if already loaded
    if (is_loaded(plugin_id)) {
        std::cerr << "Plugin already loaded: " << plugin_id << std::endl;
        return false;
    }
    
    // Load manifest to get command list
    std::vector<std::string> command_names;
    if (!load_manifest(manifest_path, command_names)) {
        std::cerr << "Failed to load manifest: " << manifest_path << std::endl;
        return false;
    }
    
    // Load .so file
    void* handle = dlopen(plugin_path.c_str(), RTLD_LAZY);
    if (!handle) {
        std::cerr << "Failed to load plugin: " << dlerror() << std::endl;
        return false;
    }
    
    // Create plugin info
    auto plugin = std::make_shared<PluginInfo>();
    plugin->plugin_id = plugin_id;
    plugin->plugin_name = plugin_id;  // Could parse from manifest
    plugin->version = "1.0.0";         // Could parse from manifest
    plugin->handle = handle;
    
    // Load command functions
    for (const auto& cmd_name : command_names) {
        // Convention: function name is "cmd_<command_name>"
        std::string func_name = "cmd_" + cmd_name;
        
        // Clear any existing errors
        dlerror();
        
        // Load function symbol
        PluginCommandFunc func = (PluginCommandFunc)dlsym(handle, func_name.c_str());
        const char* error = dlerror();
        
        if (error) {
            std::cerr << "Warning: Could not load function " << func_name 
                     << ": " << error << std::endl;
            continue;
        }
        
        plugin->commands[cmd_name] = func;
        std::cout << "Loaded command: " << cmd_name << std::endl;
    }
    
    if (plugin->commands.empty()) {
        std::cerr << "No commands loaded from plugin" << std::endl;
        dlclose(handle);
        Logger::getInstance().logPluginLoad(plugin_id, false, "No commands loaded");
        return false;
    }
    
    plugins_[plugin_id] = plugin;
    std::cout << "Plugin loaded: " << plugin_id 
             << " (" << plugin->commands.size() << " commands)" << std::endl;
    
    Logger::getInstance().logPluginLoad(plugin_id, true);
    
    return true;
}

bool PluginLoader::unload_plugin(const std::string& plugin_id) {
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end()) {
        return false;
    }
    
    if (it->second->handle) {
        dlclose(it->second->handle);
    }
    
    plugins_.erase(it);
    std::cout << "Plugin unloaded: " << plugin_id << std::endl;
    
    Logger::getInstance().logPluginUnload(plugin_id);
    
    return true;
}

bool PluginLoader::is_loaded(const std::string& plugin_id) const {
    return plugins_.find(plugin_id) != plugins_.end();
}

std::shared_ptr<PluginInfo> PluginLoader::get_plugin(const std::string& plugin_id) {
    auto it = plugins_.find(plugin_id);
    return (it != plugins_.end()) ? it->second : nullptr;
}

std::string PluginLoader::execute_command(const std::string& plugin_id,
                                         const std::string& command,
                                         const std::string& context) {
    auto plugin = get_plugin(plugin_id);
    if (!plugin) {
        Logger::getInstance().logCommandInvocation("unknown", plugin_id, command, false, "Plugin not loaded");
        return "{\"status\":\"error\",\"error\":\"Plugin not loaded\"}";
    }
    
    auto cmd_it = plugin->commands.find(command);
    if (cmd_it == plugin->commands.end()) {
        Logger::getInstance().logCommandInvocation("unknown", plugin_id, command, false, "Command not found");
        return "{\"status\":\"error\",\"error\":\"Command not found\"}";
    }
    
    try {
        // Execute plugin command
        std::string result = cmd_it->second(context);
        Logger::getInstance().logCommandInvocation("unknown", plugin_id, command, true);
        return result;
    } catch (const std::exception& e) {
        std::ostringstream error;
        error << "{\"status\":\"error\",\"error\":\"Plugin exception: " 
              << e.what() << "\"}";
        Logger::getInstance().logCommandInvocation("unknown", plugin_id, command, false, e.what());
        return error.str();
    } catch (...) {
        Logger::getInstance().logCommandInvocation("unknown", plugin_id, command, false, "Unknown exception");
        return "{\"status\":\"error\",\"error\":\"Unknown plugin exception\"}";
    }
}

std::vector<std::string> PluginLoader::list_plugins() const {
    std::vector<std::string> result;
    result.reserve(plugins_.size());
    
    for (const auto& pair : plugins_) {
        result.push_back(pair.first);
    }
    
    return result;
}

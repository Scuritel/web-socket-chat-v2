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
                                 std::shared_ptr<PluginInfo> plugin) {
    std::ifstream file(manifest_path);
    if (!file.is_open()) {
        std::cerr << "Failed to open manifest: " << manifest_path << std::endl;
        return false;
    }
    
    // Simple JSON parsing to extract command names and descriptions
    std::string content((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
    
    // Extract plugin name (try "plugin_name" first, then fall back to "name")
    size_t name_pos = content.find("\"plugin_name\":");
    size_t search_offset = 14; // length of "plugin_name":
    if (name_pos == std::string::npos) {
        name_pos = content.find("\"name\":");
        search_offset = 7; // length of "name":
    }
    if (name_pos != std::string::npos) {
        size_t quote1 = content.find("\"", name_pos + search_offset);
        size_t quote2 = content.find("\"", quote1 + 1);
        if (quote1 != std::string::npos && quote2 != std::string::npos) {
            plugin->name = content.substr(quote1 + 1, quote2 - quote1 - 1);
        }
    }
    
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
    
    // Parse each command object
    size_t pos = 0;
    while ((pos = commands_section.find("{", pos)) != std::string::npos) {
        size_t obj_end = commands_section.find("}", pos);
        if (obj_end == std::string::npos) break;
        
        std::string obj = commands_section.substr(pos, obj_end - pos + 1);
        
        ManifestCommand cmd;
        
        // Extract name
        size_t name_start = obj.find("\"name\":");
        if (name_start != std::string::npos) {
            size_t q1 = obj.find("\"", name_start + 7);
            size_t q2 = obj.find("\"", q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) {
                cmd.name = obj.substr(q1 + 1, q2 - q1 - 1);
            }
        }
        
        // Extract description
        size_t desc_start = obj.find("\"description\":");
        if (desc_start != std::string::npos) {
            size_t q1 = obj.find("\"", desc_start + 14);
            size_t q2 = obj.find("\"", q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) {
                cmd.description = obj.substr(q1 + 1, q2 - q1 - 1);
            }
        }
        
        // Extract function
        size_t func_start = obj.find("\"function\":");
        if (func_start != std::string::npos) {
            size_t q1 = obj.find("\"", func_start + 11);
            size_t q2 = obj.find("\"", q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) {
                cmd.function = obj.substr(q1 + 1, q2 - q1 - 1);
            }
        }
        
        if (!cmd.name.empty()) {
            plugin->manifest_commands.push_back(cmd);
        }
        
        pos = obj_end + 1;
    }
    
    // Manifest is valid as long as it has the commands array (even if empty)
    // Plugins can provide just transformation hooks without commands
    return true;
}

bool PluginLoader::load_plugin(const std::string& plugin_id,
                               const std::string& plugin_path,
                               const std::string& manifest_path) {
    // Check if already loaded
    if (is_loaded(plugin_id)) {
        std::cerr << "Plugin already loaded: " << plugin_id << std::endl;
        return false;
    }
    
    // Create plugin info
    auto plugin = std::make_shared<PluginInfo>();
    plugin->plugin_id = plugin_id;
    plugin->plugin_name = plugin_id;
    plugin->version = "1.0.0";
    plugin->handle = nullptr;  // Will be set after loading manifest
    
    // Load manifest to get command list and metadata
    if (!load_manifest(manifest_path, plugin)) {
        std::cerr << "Failed to load manifest: " << manifest_path << std::endl;
        return false;
    }
    
    // Load .so file
    void* handle = dlopen(plugin_path.c_str(), RTLD_LAZY);
    if (!handle) {
        std::cerr << "Failed to load plugin: " << dlerror() << std::endl;
        return false;
    }
    
    plugin->handle = handle;
    
    // Load command functions based on manifest
    for (const auto& manifest_cmd : plugin->manifest_commands) {
        // Use function name from manifest, or fallback to "cmd_<name>"
        std::string func_name = manifest_cmd.function.empty() ? 
                               ("cmd_" + manifest_cmd.name) : 
                               manifest_cmd.function;
        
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
        
        plugin->commands[manifest_cmd.name] = func;
        std::cout << "Loaded command: " << manifest_cmd.name << std::endl;
    }
    
    // Load optional extension functions
    
    // 1. Message transformation hook
    dlerror();  // Clear errors
    plugin->transform_message = (PluginTransformFunc)dlsym(handle, "transform_message");
    if (dlerror() == nullptr && plugin->transform_message != nullptr) {
        std::cout << "  ✓ Loaded transform_message hook" << std::endl;
        plugin->has_transform = true;
    } else {
        plugin->transform_message = nullptr;
        plugin->has_transform = false;
    }
    
    // 2. Lifecycle callbacks
    dlerror();
    plugin->on_load = (PluginOnLoadFunc)dlsym(handle, "on_load");
    if (dlerror() != nullptr) {
        plugin->on_load = nullptr;
    } else if (plugin->on_load != nullptr) {
        std::cout << "  ✓ Loaded on_load callback" << std::endl;
    }
    
    dlerror();
    plugin->on_unload = (PluginOnUnloadFunc)dlsym(handle, "on_unload");
    if (dlerror() != nullptr) {
        plugin->on_unload = nullptr;
    }
    
    dlerror();
    plugin->save_state = (PluginSaveStateFunc)dlsym(handle, "save_state");
    if (dlerror() != nullptr) {
        plugin->save_state = nullptr;
    }
    
    // Validate that plugin provides at least some functionality
    if (plugin->commands.empty() && !plugin->has_transform) {
        std::cerr << "Plugin provides no commands or extension hooks" << std::endl;
        dlclose(handle);
        Logger::getInstance().logPluginLoad(plugin_id, false, "No functionality provided");
        return false;
    }
    
    plugins_[plugin_id] = plugin;
    
    // Build informative load message
    std::stringstream load_msg;
    load_msg << "Plugin loaded: " << plugin_id;
    if (!plugin->commands.empty()) {
        load_msg << " (" << plugin->commands.size() << " commands)";
    }
    if (plugin->has_transform) {
        load_msg << " [transform]";
    }
    std::cout << load_msg.str() << std::endl;
    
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

std::vector<std::string> PluginLoader::get_all_plugin_ids() const {
    return list_plugins();
}

PluginTransformFunc PluginLoader::get_transform_function(const std::string& plugin_id) {
    auto plugin = get_plugin(plugin_id);
    return plugin ? plugin->transform_message : nullptr;
}

PluginOnLoadFunc PluginLoader::get_on_load_function(const std::string& plugin_id) {
    auto plugin = get_plugin(plugin_id);
    return plugin ? plugin->on_load : nullptr;
}

PluginSaveStateFunc PluginLoader::get_save_state_function(const std::string& plugin_id) {
    auto plugin = get_plugin(plugin_id);
    return plugin ? plugin->save_state : nullptr;
}

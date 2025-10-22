// Plugin Loader - Dynamic loading of .so plugins
#ifndef PLUGIN_LOADER_H
#define PLUGIN_LOADER_H

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <functional>

// Plugin function signature
// Takes JSON context and returns JSON result
typedef std::string (*PluginCommandFunc)(const std::string& context);

// Message transformation function signature
// Takes message context JSON, returns transformation result JSON or nullptr
typedef const char* (*PluginTransformFunc)(const char* context);

// Lifecycle callbacks
typedef void (*PluginOnLoadFunc)(const char* state_dir);
typedef void (*PluginOnUnloadFunc)();
typedef void (*PluginSaveStateFunc)(const char* state_dir);

// Manifest command info
struct ManifestCommand {
    std::string name;
    std::string description;
    std::string function;
};

// Plugin info structure
struct PluginInfo {
    std::string plugin_id;
    std::string plugin_name;
    std::string name;  // Display name from manifest
    std::string version;
    void* handle;  // dlopen handle
    std::unordered_map<std::string, PluginCommandFunc> commands;
    std::vector<ManifestCommand> manifest_commands;  // Command metadata
    
    // Extension hooks (optional, may be nullptr)
    PluginTransformFunc transform_message;  // Message transformation hook
    PluginOnLoadFunc on_load;               // Called when plugin loads
    PluginOnUnloadFunc on_unload;           // Called when plugin unloads
    PluginSaveStateFunc save_state;         // Called to persist state
    
    bool has_transform;  // Flag from manifest
    bool requires_admin;  // Requires admin privileges
};

class PluginLoader {
public:
    PluginLoader();
    ~PluginLoader();
    
    // Load plugin from .so file
    bool load_plugin(const std::string& plugin_id, 
                    const std::string& plugin_path,
                    const std::string& manifest_path);
    
    // Unload plugin
    bool unload_plugin(const std::string& plugin_id);
    
    // Check if plugin is loaded
    bool is_loaded(const std::string& plugin_id) const;
    
    // Get plugin info
    std::shared_ptr<PluginInfo> get_plugin(const std::string& plugin_id);
    
    // Execute plugin command
    std::string execute_command(const std::string& plugin_id,
                               const std::string& command,
                               const std::string& context);
    
    // List all loaded plugins
    std::vector<std::string> list_plugins() const;
    
    // Get all plugin IDs
    std::vector<std::string> get_all_plugin_ids() const;
    
    // Get transformation function for a plugin (returns nullptr if not available)
    PluginTransformFunc get_transform_function(const std::string& plugin_id);
    
    // Get lifecycle functions
    PluginOnLoadFunc get_on_load_function(const std::string& plugin_id);
    PluginSaveStateFunc get_save_state_function(const std::string& plugin_id);

private:
    std::unordered_map<std::string, std::shared_ptr<PluginInfo>> plugins_;
    
    // Load manifest JSON
    bool load_manifest(const std::string& manifest_path,
                      std::shared_ptr<PluginInfo> plugin);
};

#endif // PLUGIN_LOADER_H

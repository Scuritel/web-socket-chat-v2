// Plugin Manager - Coordinates plugin lifecycle between web and socket servers
#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include "plugin_loader.h"
#include <string>
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>

// Callback for plugin lifecycle events
// Parameters: plugin_id, event_type ("loaded" or "unloaded"), plugin_name, command_count
typedef std::function<void(const std::string&, const std::string&, const std::string&, int)> PluginEventCallback;

class PluginManager {
public:
    PluginManager(std::shared_ptr<PluginLoader> loader, 
                 const std::string& plugins_path);
    ~PluginManager();
    
    // Start background monitoring thread
    void start_monitoring();
    
    // Stop background monitoring thread
    void stop_monitoring();
    
    // Check for plugin state changes and apply them
    void check_and_apply_changes();
    
    // Set callback for plugin lifecycle events
    void set_event_callback(PluginEventCallback callback);
    
private:
    std::shared_ptr<PluginLoader> loader_;
    std::string plugins_path_;
    std::atomic<bool> running_;
    std::unique_ptr<std::thread> monitor_thread_;
    PluginEventCallback event_callback_;
    
    // Check if plugin should be enabled based on .enabled flag
    bool should_be_enabled(const std::string& plugin_id);
    
    // Scan plugins directory for plugins
    void scan_plugins();
};

#endif // PLUGIN_MANAGER_H

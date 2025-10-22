// Plugin Manager Implementation
#include "plugin_manager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <unistd.h>

namespace fs = std::filesystem;

PluginManager::PluginManager(std::shared_ptr<PluginLoader> loader,
                           const std::string& plugins_path)
    : loader_(loader), plugins_path_(plugins_path), running_(false) {}

PluginManager::~PluginManager() {
    stop_monitoring();
}

void PluginManager::set_event_callback(PluginEventCallback callback) {
    event_callback_ = callback;
}

void PluginManager::start_monitoring() {
    if (running_) {
        return;
    }
    
    running_ = true;
    monitor_thread_ = std::make_unique<std::thread>([this]() {
        std::cout << "Plugin manager monitoring started" << std::endl;
        
        while (running_) {
            check_and_apply_changes();
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        
        std::cout << "Plugin manager monitoring stopped" << std::endl;
    });
}

void PluginManager::stop_monitoring() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (monitor_thread_ && monitor_thread_->joinable()) {
        monitor_thread_->join();
    }
}

bool PluginManager::should_be_enabled(const std::string& plugin_id) {
    std::string enabled_file = plugins_path_ + "/" + plugin_id + "/.enabled";
    
    // Check if .enabled file exists
    return fs::exists(enabled_file);
}

void PluginManager::scan_plugins() {
    if (!fs::exists(plugins_path_)) {
        return;
    }
    
    try {
        for (const auto& entry : fs::directory_iterator(plugins_path_)) {
            if (!entry.is_directory()) {
                continue;
            }
            
            std::string plugin_id = entry.path().filename().string();
            
            // Skip examples directory
            if (plugin_id == "examples") {
                continue;
            }
            
            bool should_enable = should_be_enabled(plugin_id);
            bool is_loaded = loader_->is_loaded(plugin_id);
            
            // State transition logic
            if (should_enable && !is_loaded) {
                // Plugin should be enabled but isn't loaded -> load it
                std::string plugin_path = entry.path().string() + "/" + "lib" + plugin_id;
                
                // Try common extensions and naming conventions
                std::vector<std::string> extensions = {".so", ".dll", ".dylib"};
                std::string actual_plugin_path;
                
                for (const auto& ext : extensions) {
                    // Try: lib<plugin-id>.so
                    std::string test_path = plugin_path + ext;
                    if (fs::exists(test_path)) {
                        actual_plugin_path = test_path;
                        break;
                    }
                    
                    // Try: cyg<plugin-id>.dll (Cygwin convention)
                    test_path = entry.path().string() + "/cyg" + plugin_id + ext;
                    if (fs::exists(test_path)) {
                        actual_plugin_path = test_path;
                        break;
                    }
                    
                    // Try: plugin.so / plugin.dll (uploaded via web interface)
                    test_path = entry.path().string() + "/plugin" + ext;
                    if (fs::exists(test_path)) {
                        actual_plugin_path = test_path;
                        break;
                    }
                }
                
                if (actual_plugin_path.empty()) {
                    std::cerr << "Plugin binary not found for: " << plugin_id << std::endl;
                    continue;
                }
                
                std::string manifest_path = entry.path().string() + "/manifest.json";
                
                if (!fs::exists(manifest_path)) {
                    std::cerr << "Manifest not found for: " << plugin_id << std::endl;
                    continue;
                }
                
                std::cout << "Loading plugin: " << plugin_id << " from " << actual_plugin_path << std::endl;
                bool success = loader_->load_plugin(plugin_id, actual_plugin_path, manifest_path);
                
                if (success) {
                    std::cout << "✓ Plugin loaded: " << plugin_id << std::endl;
                    
                    // Notify clients about plugin load
                    if (event_callback_) {
                        auto plugin = loader_->get_plugin(plugin_id);
                        if (plugin) {
                            int command_count = plugin->commands.size();
                            std::string plugin_name = plugin->name.empty() ? plugin_id : plugin->name;
                            event_callback_(plugin_id, "loaded", plugin_name, command_count);
                        }
                    }
                } else {
                    std::cerr << "✗ Failed to load plugin: " << plugin_id << std::endl;
                }
            }
            else if (!should_enable && is_loaded) {
                // Plugin should be disabled but is loaded -> unload it
                std::cout << "Unloading plugin: " << plugin_id << std::endl;
                
                // Get plugin info before unloading
                std::string plugin_name = plugin_id;
                if (event_callback_) {
                    auto plugin = loader_->get_plugin(plugin_id);
                    if (plugin) {
                        plugin_name = plugin->name.empty() ? plugin_id : plugin->name;
                    }
                }
                
                bool success = loader_->unload_plugin(plugin_id);
                
                if (success) {
                    std::cout << "✓ Plugin unloaded: " << plugin_id << std::endl;
                    
                    // Notify clients about plugin unload
                    if (event_callback_) {
                        event_callback_(plugin_id, "unloaded", plugin_name, 0);
                    }
                } else {
                    std::cerr << "✗ Failed to unload plugin: " << plugin_id << std::endl;
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error scanning plugins: " << e.what() << std::endl;
    }
}

void PluginManager::check_and_apply_changes() {
    scan_plugins();
}

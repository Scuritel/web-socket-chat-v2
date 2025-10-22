#include "kill_switch.h"
#include "logger.h"
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

KillSwitch& KillSwitch::getInstance() {
    static KillSwitch instance;
    return instance;
}

KillSwitch::KillSwitch() : disabled_(false) {
    // Default path: server/web/data/kill_switch.json (relative to executable)
    state_file_ = "../../web/data/kill_switch.json";
    
    // Try to load initial state
    load_state();
}

bool KillSwitch::load_state() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check if file exists
    if (!fs::exists(state_file_)) {
        // Default to enabled (not disabled) if file doesn't exist
        disabled_ = false;
        return false;
    }
    
    try {
        std::ifstream file(state_file_);
        if (!file.is_open()) {
            return false;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        
        // Simple JSON parsing: look for "disabled": true/false
        size_t disabled_pos = content.find("\"disabled\"");
        if (disabled_pos != std::string::npos) {
            size_t colon = content.find(":", disabled_pos);
            size_t true_pos = content.find("true", colon);
            size_t false_pos = content.find("false", colon);
            
            if (true_pos != std::string::npos && 
                (false_pos == std::string::npos || true_pos < false_pos)) {
                disabled_ = true;
            } else {
                disabled_ = false;
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        Logger::getInstance().logError("KILL_SWITCH", 
            std::string("Failed to load kill-switch state: ") + e.what());
        return false;
    }
}

bool KillSwitch::is_disabled() {
    std::lock_guard<std::mutex> lock(mutex_);
    return disabled_;
}

void KillSwitch::refresh() {
    load_state();
}

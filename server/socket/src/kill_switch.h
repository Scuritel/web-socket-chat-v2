#ifndef KILL_SWITCH_H
#define KILL_SWITCH_H

#include <string>
#include <fstream>
#include <mutex>

/**
 * Kill-switch checker for plugin system
 * Reads state from server/web/data/kill_switch.json
 */
class KillSwitch {
public:
    static KillSwitch& getInstance();
    
    /**
     * Check if plugins are currently disabled
     * Returns true if kill-switch is active (plugins disabled)
     */
    bool is_disabled();
    
    /**
     * Force refresh from disk (called periodically)
     */
    void refresh();

private:
    KillSwitch();
    ~KillSwitch() = default;
    KillSwitch(const KillSwitch&) = delete;
    KillSwitch& operator=(const KillSwitch&) = delete;

    bool load_state();
    
    bool disabled_;
    std::mutex mutex_;
    std::string state_file_;
};

#endif // KILL_SWITCH_H

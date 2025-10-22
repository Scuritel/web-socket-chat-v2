#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <ctime>
#include <sstream>

/**
 * Simple C++ logger for WebSocket server audit trail
 * Logs command invocations, plugin lifecycle events, and errors
 */
class Logger {
public:
    enum Level {
        INFO,
        WARN,
        ERROR
    };

    static Logger& getInstance();
    
    void logCommandInvocation(
        const std::string& client_id,
        const std::string& plugin_id,
        const std::string& command,
        bool success,
        const std::string& error_msg = ""
    );
    
    void logPluginLoad(const std::string& plugin_id, bool success, const std::string& error_msg = "");
    void logPluginUnload(const std::string& plugin_id);
    void logError(const std::string& category, const std::string& message);
    void logInfo(const std::string& category, const std::string& message);
    void logWarning(const std::string& category, const std::string& message);

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void writeLog(Level level, const std::string& category, const std::string& message, const std::string& extra = "");
    std::string getCurrentTimestamp();
    std::string levelToString(Level level);

    std::ofstream audit_file_;
    std::ofstream error_file_;
    std::mutex log_mutex_;
};

#endif // LOGGER_H

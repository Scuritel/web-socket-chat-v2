#include "logger.h"
#include <iostream>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::Logger() {
    // Create logs directory if it doesn't exist
    fs::path log_dir = fs::path("logs");
    if (!fs::exists(log_dir)) {
        try {
            fs::create_directories(log_dir);
        } catch (const std::exception& e) {
            std::cerr << "Failed to create log directory: " << e.what() << std::endl;
        }
    }

    // Open log files
    audit_file_.open("logs/socket_audit.log", std::ios::app);
    error_file_.open("logs/socket_errors.log", std::ios::app);

    if (!audit_file_.is_open()) {
        std::cerr << "Failed to open audit log file" << std::endl;
    }
    if (!error_file_.is_open()) {
        std::cerr << "Failed to open error log file" << std::endl;
    }
}

Logger::~Logger() {
    if (audit_file_.is_open()) {
        audit_file_.close();
    }
    if (error_file_.is_open()) {
        error_file_.close();
    }
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

std::string Logger::levelToString(Level level) {
    switch (level) {
        case INFO: return "INFO";
        case WARN: return "WARN";
        case ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void Logger::writeLog(Level level, const std::string& category, const std::string& message, const std::string& extra) {
    std::lock_guard<std::mutex> lock(log_mutex_);
    
    std::ostringstream log_entry;
    log_entry << "{\"timestamp\":\"" << getCurrentTimestamp() << "\","
              << "\"level\":\"" << levelToString(level) << "\","
              << "\"category\":\"" << category << "\","
              << "\"message\":\"" << message << "\"";
    
    if (!extra.empty()) {
        log_entry << "," << extra;
    }
    
    log_entry << "}" << std::endl;

    // Write to appropriate file
    if (level == ERROR && error_file_.is_open()) {
        error_file_ << log_entry.str();
        error_file_.flush();
    }
    
    if (audit_file_.is_open()) {
        audit_file_ << log_entry.str();
        audit_file_.flush();
    }

    // Also print errors to stderr
    if (level == ERROR) {
        std::cerr << log_entry.str();
    }
}

void Logger::logCommandInvocation(
    const std::string& client_id,
    const std::string& plugin_id,
    const std::string& command,
    bool success,
    const std::string& error_msg
) {
    std::ostringstream extra;
    extra << "\"client_id\":\"" << client_id << "\","
          << "\"plugin_id\":\"" << plugin_id << "\","
          << "\"command\":\"" << command << "\","
          << "\"success\":" << (success ? "true" : "false");
    
    if (!error_msg.empty()) {
        extra << ",\"error\":\"" << error_msg << "\"";
    }

    writeLog(success ? INFO : ERROR, "COMMAND_INVOCATION", 
             success ? "Plugin command executed" : "Plugin command failed",
             extra.str());
}

void Logger::logPluginLoad(const std::string& plugin_id, bool success, const std::string& error_msg) {
    std::ostringstream extra;
    extra << "\"plugin_id\":\"" << plugin_id << "\","
          << "\"success\":" << (success ? "true" : "false");
    
    if (!error_msg.empty()) {
        extra << ",\"error\":\"" << error_msg << "\"";
    }

    writeLog(success ? INFO : ERROR, "PLUGIN_LOAD",
             success ? "Plugin loaded successfully" : "Failed to load plugin",
             extra.str());
}

void Logger::logPluginUnload(const std::string& plugin_id) {
    std::ostringstream extra;
    extra << "\"plugin_id\":\"" << plugin_id << "\"";
    
    writeLog(INFO, "PLUGIN_UNLOAD", "Plugin unloaded", extra.str());
}

void Logger::logError(const std::string& category, const std::string& message) {
    writeLog(ERROR, category, message);
}

void Logger::logInfo(const std::string& category, const std::string& message) {
    writeLog(INFO, category, message);
}

void Logger::logWarning(const std::string& category, const std::string& message) {
    writeLog(WARN, category, message);
}

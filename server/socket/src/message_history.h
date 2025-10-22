#pragma once

#include <string>
#include <vector>
#include <deque>
#include <mutex>
#include <chrono>

struct MessageRecord {
    std::string message_id;
    std::string sender_id;
    std::string sender_name;
    std::string content;
    std::string type;  // "broadcast", "direct", "plugin"
    std::string target_id;  // For direct messages
    std::chrono::system_clock::time_point timestamp;
};

class MessageHistory {
public:
    MessageHistory(size_t max_messages = 1000);
    
    // Add a message to history
    void add_message(const std::string& sender_id,
                    const std::string& sender_name,
                    const std::string& content,
                    const std::string& type = "broadcast",
                    const std::string& target_id = "");
    
    // Get last N messages
    std::vector<MessageRecord> get_last_messages(size_t count = 100) const;
    
    // Get messages from specific user
    std::vector<MessageRecord> get_user_messages(const std::string& client_id, size_t count = 100) const;
    
    // Get last message globally
    MessageRecord get_last_message() const;
    
    // Get last message from specific user
    MessageRecord get_last_user_message(const std::string& client_id) const;
    
    // Get message count
    size_t get_total_count() const;
    size_t get_user_count(const std::string& client_id) const;
    
    // Get statistics
    size_t get_broadcast_count() const;
    size_t get_private_count() const;
    
    // Clear history
    void clear();

private:
    mutable std::mutex mutex_;
    std::deque<MessageRecord> messages_;
    size_t max_messages_;
    size_t total_count_;  // Total messages ever (even if pruned)
    
    std::string generate_message_id();
};

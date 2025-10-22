#include "message_history.h"
#include <sstream>
#include <iomanip>
#include <algorithm>

MessageHistory::MessageHistory(size_t max_messages)
    : max_messages_(max_messages), total_count_(0) {}

std::string MessageHistory::generate_message_id() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    std::ostringstream oss;
    oss << "msg-" << ms << "-" << (total_count_ + 1);
    return oss.str();
}

void MessageHistory::add_message(const std::string& sender_id,
                                 const std::string& sender_name,
                                 const std::string& content,
                                 const std::string& type,
                                 const std::string& target_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    MessageRecord record;
    record.message_id = generate_message_id();
    record.sender_id = sender_id;
    record.sender_name = sender_name;
    record.content = content;
    record.type = type;
    record.target_id = target_id;
    record.timestamp = std::chrono::system_clock::now();
    
    messages_.push_back(record);
    total_count_++;
    
    // Prune old messages if we exceed max
    while (messages_.size() > max_messages_) {
        messages_.pop_front();
    }
}

std::vector<MessageRecord> MessageHistory::get_last_messages(size_t count) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MessageRecord> result;
    size_t start = messages_.size() > count ? messages_.size() - count : 0;
    
    for (size_t i = start; i < messages_.size(); ++i) {
        result.push_back(messages_[i]);
    }
    
    return result;
}

std::vector<MessageRecord> MessageHistory::get_user_messages(const std::string& client_id, size_t count) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MessageRecord> result;
    
    // Iterate backwards to get most recent first
    for (auto it = messages_.rbegin(); it != messages_.rend() && result.size() < count; ++it) {
        if (it->sender_id == client_id) {
            result.push_back(*it);
        }
    }
    
    // Reverse to get chronological order
    std::reverse(result.begin(), result.end());
    
    return result;
}

MessageRecord MessageHistory::get_last_message() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (messages_.empty()) {
        return MessageRecord{};
    }
    
    return messages_.back();
}

MessageRecord MessageHistory::get_last_user_message(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Search backwards for last message from this user
    for (auto it = messages_.rbegin(); it != messages_.rend(); ++it) {
        if (it->sender_id == client_id) {
            return *it;
        }
    }
    
    return MessageRecord{};
}

size_t MessageHistory::get_total_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return total_count_;
}

size_t MessageHistory::get_user_count(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t count = 0;
    for (const auto& msg : messages_) {
        if (msg.sender_id == client_id) {
            count++;
        }
    }
    
    return count;
}

size_t MessageHistory::get_broadcast_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t count = 0;
    for (const auto& msg : messages_) {
        if (msg.type == "broadcast") {
            count++;
        }
    }
    
    return count;
}

size_t MessageHistory::get_private_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t count = 0;
    for (const auto& msg : messages_) {
        if (msg.type == "direct") {
            count++;
        }
    }
    
    return count;
}

void MessageHistory::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    messages_.clear();
    total_count_ = 0;
}

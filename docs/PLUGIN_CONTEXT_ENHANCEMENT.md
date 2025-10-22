# Plugin Context Enhancement

## Overview

As of version 2.0, all plugins receive **rich context** containing information about the sender, connected users, message history, and server statistics. This enables plugins to implement stateful commands that were previously impossible.

## Context Structure

When a plugin command is invoked, it receives a JSON context string with the following structure:

```json
{
  "sender": {
    "client_id": "user-abc123",
    "display_name": "John Doe",
    "socket_fd": 4
  },
  "users": [
    {
      "client_id": "user-abc123",
      "display_name": "John Doe"
    },
    {
      "client_id": "user-xyz789",
      "display_name": "Jane Smith"
    }
  ],
  "message_history": [
    {
      "message_id": "msg-1729598400000-1",
      "sender_id": "user-abc123",
      "sender_name": "John Doe",
      "content": "Hello everyone!",
      "type": "broadcast"
    },
    {
      "message_id": "msg-1729598401000-2",
      "sender_id": "user-xyz789",
      "sender_name": "Jane Smith",
      "content": "Hi John!",
      "type": "direct",
      "target_id": "user-abc123"
    }
  ],
  "server_stats": {
    "connected_users": 2,
    "total_messages": 42,
    "broadcast_messages": 38,
    "private_messages": 4
  },
  "params": {
    "message": "user input here"
  }
}
```

## Context Fields

### `sender` (object)
Information about the client who invoked the plugin command.

- `client_id` (string): Unique identifier for the client
- `display_name` (string): Display name of the client
- `socket_fd` (number): File descriptor of the client's socket connection

**Note**: `sender` will be `null` if the command is invoked by an unregistered client (shouldn't happen in practice).

### `users` (array)
List of all currently connected and registered users.

Each user object contains:
- `client_id` (string): Unique identifier
- `display_name` (string): Display name

**Use cases**:
- User count commands
- List connected users
- Validate target users for direct messaging
- Calculate user statistics

### `message_history` (array)
Recent messages (up to 100 by default, configurable up to 1000).

Each message record contains:
- `message_id` (string): Unique message identifier (format: `msg-{timestamp}-{count}`)
- `sender_id` (string): Client ID of the sender
- `sender_name` (string): Display name of the sender
- `content` (string): Message content
- `type` (string): Message type - `"broadcast"`, `"direct"`, or `"plugin"`
- `target_id` (string, optional): For direct messages, the target client ID

**Use cases**:
- Get last message(s)
- Count messages per user
- Search message history
- Message statistics and analytics
- Spam detection

### `server_stats` (object)
Aggregate server statistics.

- `connected_users` (number): Current count of connected users
- `total_messages` (number): Total messages ever sent (including pruned history)
- `broadcast_messages` (number): Count of broadcast messages in current history
- `private_messages` (number): Count of private/direct messages in current history

**Use cases**:
- Server status commands
- Usage statistics
- Health monitoring

### `params` (object)
Original parameters passed from the client, preserved as-is.

For shortcut commands like `/echo hello`, this will be `{"message": "hello"}`.

## Example: Accessing Context in C++

### Extract Sender Information

```cpp
#include <string>
#include <sstream>

std::string extract_string(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":\"";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return "";
    }
    
    start += pattern.length();
    size_t end = start;
    
    // Find closing quote, handling escaped quotes
    while (end < json.length()) {
        if (json[end] == '"' && (end == 0 || json[end-1] != '\\')) {
            break;
        }
        ++end;
    }
    
    return json.substr(start, end - start);
}

extern "C" PLUGIN_API std::string cmd_whoami(const std::string& context) {
    std::string client_id = extract_string(context, "client_id");
    std::string display_name = extract_string(context, "display_name");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"message\":\"You are " << display_name << " (" << client_id << ")\"}";
    return response.str();
}
```

### Count Users

```cpp
int count_array_items(const std::string& json, const std::string& array_key) {
    std::string pattern = "\"" + array_key + "\":[";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return 0;
    }
    
    start += pattern.length();
    int count = 0;
    int depth = 1;
    bool empty = true;
    
    for (size_t i = start; i < json.length() && depth > 0; ++i) {
        if (json[i] == '[') depth++;
        else if (json[i] == ']') depth--;
        else if (json[i] == ',' && depth == 1) count++;
        else if (depth == 1 && json[i] != ' ' && json[i] != '\n' && json[i] != ']') {
            empty = false;
        }
    }
    
    return empty ? 0 : count + 1;
}

extern "C" PLUGIN_API std::string cmd_user_count(const std::string& context) {
    int user_count = count_array_items(context, "users");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",\"count\":" << user_count << "}";
    return response.str();
}
```

### Extract Server Stats

```cpp
int extract_number(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return 0;
    }
    
    start += pattern.length();
    
    // Skip whitespace
    while (start < json.length() && (json[start] == ' ' || json[start] == '\t')) {
        ++start;
    }
    
    // Extract number
    size_t end = start;
    while (end < json.length() && (std::isdigit(json[end]) || json[end] == '-')) {
        ++end;
    }
    
    if (end > start) {
        return std::stoi(json.substr(start, end - start));
    }
    
    return 0;
}

extern "C" PLUGIN_API std::string cmd_stats(const std::string& context) {
    int connected_users = extract_number(context, "connected_users");
    int total_messages = extract_number(context, "total_messages");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"users\":" << connected_users << ",";
    response << "\"messages\":" << total_messages << "}";
    return response.str();
}
```

## Complete Example: Stats Plugin

See `server/plugins/examples/stats-plugin/` for a complete working example that demonstrates:

- Getting server statistics (`/stats`)
- Counting connected users (`/user_count`)
- Retrieving last message (`/last_message`)
- Getting sender information (`/user_info`)
- Message count statistics (`/message_count`)

## Backward Compatibility

Existing plugins continue to work! The `params` field in the context contains the original parameters that were passed to plugins before v2.0.

**Old style**: Plugin receives `{"message": "hello"}`  
**New style**: Plugin receives full context with `params: {"message": "hello"}`

If your plugin only needs `params`, you can extract it:

```cpp
extern "C" PLUGIN_API std::string cmd_echo(const std::string& context) {
    // Extract params.message
    std::string message = extract_string(context, "message");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",\"message\":\"" << message << "\"}";
    return response.str();
}
```

## Commands Now Possible

With rich context, you can now implement:

### User Information Commands
- ✅ `last_writer` - Get last user who wrote
- ✅ `current_user_count` - Count connected users
- ✅ `client_ip` - Get client IP (requires additional context field)
- ✅ `avg_name_length` - Calculate average name length

### Message History Commands
- ✅ `last_message` - Get last message
- ✅ `message_count` - Total message count
- ✅ `user_message_count` - Messages from specific user
- ✅ `authors_of_messages` - List message authors
- ✅ `repeat_last_private` - Repeat last private message

### Statistics Commands
- ✅ `global_public_message_count` - Broadcast message count
- ✅ `user_private_message_count_public` - Private message count
- ✅ `user_statistics_ui` - User statistics

### Text Transformation Commands
- ✅ All text transformations (already possible, now with context)
- ✅ `first2_last2_each_word`, `alphabetize_words`, etc.

### Commands Still Requiring Server Modifications
Some commands require deeper server integration:

- ❌ `kick_user` - Requires ability to disconnect sockets
- ❌ `add_user_blacklist` - Requires persistent state/filtering
- ❌ `com_send_user` - Requires COM port access
- ❌ Message routing/interception - Requires message pipeline hooks
- ❌ Anti-spam - Requires message filtering

These may be addressed in future versions through additional APIs or server hooks.

## Performance Considerations

- Message history limited to 1000 messages (configurable)
- Context is rebuilt for each plugin command
- JSON parsing in plugins should be efficient
- Consider caching parsed values if command is expensive

## Migration Guide

### Updating Existing Plugins

1. **No changes required** if you only use `params`
2. **Optional enhancement**: Extract additional context fields for richer functionality
3. **Test**: Ensure plugin works with new context structure

### Example Migration

**Before (v1.0)**:
```cpp
extern "C" PLUGIN_API std::string cmd_echo(const std::string& params) {
    std::string message = extract_string(params, "message");
    return "{\"status\":\"ok\",\"message\":\"" + message + "\"}";
}
```

**After (v2.0)** - Same functionality:
```cpp
extern "C" PLUGIN_API std::string cmd_echo(const std::string& context) {
    std::string message = extract_string(context, "message");  // Extracts from params
    return "{\"status\":\"ok\",\"message\":\"" + message + "\"}";
}
```

**After (v2.0)** - Enhanced with context:
```cpp
extern "C" PLUGIN_API std::string cmd_echo(const std::string& context) {
    std::string message = extract_string(context, "message");
    std::string sender_name = extract_string(context, "display_name");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"message\":\"[" << sender_name << "] " << message << "\"}";
    return response.str();
}
```

## Testing Context Access

Use the stats-plugin to verify context is being passed correctly:

```bash
[client]> /stats
✅ {"connected_users":1,"total_messages":5,"broadcast_messages":4,"private_messages":1}

[client]> /user_count
✅ 1

[client]> /user_info
✅ {"client_id":"user-abc123","display_name":"TestUser"}

[client]> /last_message
✅ Previous broadcast message content

[client]> /message_count
✅ 5
```

## Future Enhancements

Planned for future versions:

- **Context Filtering**: Opt-in to specific context fields to reduce payload size
- **Extended History**: Access to full message log with pagination
- **Real-time Updates**: Plugin callbacks for new messages/users
- **Persistent Storage**: Plugin-specific key-value store
- **Network Access**: Controlled external API access for plugins
- **User Metadata**: Custom per-user data storage

## Support

For questions or issues with context enhancement:
- See example plugins in `server/plugins/examples/`
- Check server logs for context JSON structure
- Report bugs with plugin name and context field causing issues

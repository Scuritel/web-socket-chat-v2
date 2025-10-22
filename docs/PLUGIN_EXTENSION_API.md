# Plugin Extension API Specification

## Overview

This document specifies the extended plugin API that enables plugins to:
1. Transform messages before delivery
2. Send messages to clients
3. Persist state across reloads
4. Access extended context (join times, IPs, metadata)

---

## 1. Message Transformation Hooks

### Purpose
Allow plugins to intercept and modify messages before they are delivered to recipients.

### Use Cases
- Convert messages to uppercase/lowercase
- Reverse words or characters
- Add prefixes/suffixes to messages
- Replace forbidden words
- Apply stylistic transformations ("zabor" style, etc.)

### API Design

#### Plugin Export Function

```cpp
// Optional export - if present, server calls for every message
extern "C" PLUGIN_API const char* transform_message(const char* context_json);
```

#### Context JSON Format

```json
{
  "message": {
    "content": "Hello world",
    "sender_id": "client-abc123",
    "sender_name": "Alice",
    "type": "broadcast",
    "target_id": "client-xyz789"  // Only for direct messages
  },
  "sender": {
    "client_id": "client-abc123",
    "display_name": "Alice",
    "socket_fd": 4
  },
  "transformation_rules": {
    // Plugin-specific configuration
    // Loaded from plugin state
  }
}
```

#### Return Value

```json
{
  "action": "transform",  // or "pass" to skip transformation
  "content": "HELLO WORLD",
  "metadata": {
    "transformed_by": "uppercase-plugin",
    "color": "#ff0000"  // Optional display metadata
  }
}
```

- Return `nullptr` or `{"action":"pass"}` to skip transformation
- Server applies transformations in plugin load order
- Multiple plugins can chain transformations

### Server Integration

**File**: `message_router.cpp`

```cpp
std::string MessageRouter::apply_transformations(
    const std::string& content,
    const std::string& sender_id,
    const std::string& type,
    const std::string& target_id = ""
) {
    std::string transformed = content;
    
    // Get all loaded plugins
    auto plugin_ids = plugin_loader_->get_all_plugin_ids();
    
    for (const auto& plugin_id : plugin_ids) {
        auto plugin = plugin_loader_->get_plugin(plugin_id);
        if (!plugin) continue;
        
        // Check if plugin has transform_message function
        auto transform_func = plugin_loader_->get_transform_function(plugin_id);
        if (!transform_func) continue;
        
        // Build context
        std::ostringstream ctx;
        ctx << "{\"message\":{";
        ctx << "\"content\":\"" << escape_json(transformed) << "\",";
        ctx << "\"sender_id\":\"" << sender_id << "\",";
        ctx << "\"type\":\"" << type << "\"";
        if (!target_id.empty()) {
            ctx << ",\"target_id\":\"" << target_id << "\"";
        }
        ctx << "}}";
        
        // Call plugin
        const char* result = transform_func(ctx.str().c_str());
        if (result) {
            // Parse result and update transformed content
            std::string result_json(result);
            std::string action = json_get_string(result_json, "action");
            if (action == "transform") {
                transformed = json_get_string(result_json, "content");
            }
        }
    }
    
    return transformed;
}
```

---

## 2. Message Sending API

### Purpose
Allow plugins to send messages/notifications to clients programmatically.

### Use Cases
- Send notifications (plugin loaded, system events)
- Multi-recipient messages
- Automated responses
- Scheduled messages

### API Design

#### Callback Function Approach

**Option A: Function Pointer in Context** (Recommended)

Plugins receive a callback function pointer that they can call to send messages.

```cpp
// Callback signature provided to plugins
typedef void (*SendMessageCallback)(
    const char* target_id,      // client_id or "*" for broadcast
    const char* message_json,   // Message content + metadata
    const char* plugin_id       // Caller identification
);

// Plugin receives this in context
// Context includes: "send_message_ptr": <address as string>
```

**Plugin Usage**:

```cpp
extern "C" PLUGIN_API const char* execute_notification_command(const char* context) {
    // Extract send_message callback from context
    SendMessageCallback send_msg = extract_send_callback(context);
    
    // Build message
    const char* msg = "{\"type\":\"notification\",\"message\":\"Alert!\"}";
    
    // Send to specific client or broadcast
    send_msg("client-abc123", msg, "notification-plugin");
    
    return "{\"status\":\"ok\",\"sent\":true}";
}
```

**Option B: Message Queue Approach**

Plugins return messages in response, server delivers them.

```json
{
  "status": "ok",
  "outgoing_messages": [
    {
      "target_id": "client-abc123",
      "message": "Notification text",
      "type": "notification"
    },
    {
      "target_id": "*",
      "message": "Broadcast announcement",
      "type": "broadcast"
    }
  ]
}
```

**Recommendation**: Use **Option A** for immediate sending, **Option B** for simple notifications.

### Server Integration

```cpp
// In message_router.cpp
void send_message_callback(const char* target_id, const char* message_json, const char* plugin_id) {
    std::string target(target_id);
    std::string msg(message_json);
    
    if (target == "*") {
        // Broadcast to all clients
        auto clients = registry_->get_all_clients();
        for (const auto& client : clients) {
            if (client->registered) {
                send_to_client(client->socket_fd, msg);
            }
        }
    } else {
        // Send to specific client
        auto client = registry_->get_client_by_id(target);
        if (client && client->registered) {
            send_to_client(client->socket_fd, msg);
        }
    }
    
    // Log plugin message
    logger_->log(INFO, "Plugin " + std::string(plugin_id) + " sent message to " + target);
}

// Add callback pointer to plugin context
std::string MessageRouter::build_plugin_context(...) {
    // ... existing context ...
    
    // Add send_message callback
    context << ",\"send_message_ptr\":\"" << (void*)&send_message_callback << "\"";
    
    // ...
}
```

---

## 3. Plugin State Persistence

### Purpose
Allow plugins to save/load configuration and persistent data across server restarts and plugin reloads.

### Use Cases
- Word blacklists
- User preferences (colors, transformations)
- Routing rules
- Accumulated statistics

### API Design

#### State Directory Structure

```
~/.plugin-state/
├── add-plugin/
│   └── config.json
├── stats-plugin/
│   ├── config.json
│   └── history.json
└── blacklist-plugin/
    └── words.json
```

Each plugin gets its own directory: `~/.plugin-state/<plugin-id>/`

#### Plugin Functions

```cpp
// Optional exports for state management

// Called when plugin loads (before any commands)
extern "C" PLUGIN_API void on_load(const char* state_dir_path);

// Called when plugin unloads
extern "C" PLUGIN_API void on_unload();

// Called periodically (every 60 seconds) to save state
extern "C" PLUGIN_API void save_state(const char* state_dir_path);
```

#### Helper Functions (Provided by Server)

Plugins can use standard C++ file I/O in their state directory:

```cpp
// In plugin code
void on_load(const char* state_dir) {
    std::string config_path = std::string(state_dir) + "/config.json";
    std::ifstream file(config_path);
    if (file.is_open()) {
        std::string config((std::istreambuf_iterator<char>(file)),
                          std::istreambuf_iterator<char>());
        // Parse and load configuration
    }
}

void save_state(const char* state_dir) {
    std::string config_path = std::string(state_dir) + "/config.json";
    std::ofstream file(config_path);
    if (file.is_open()) {
        file << get_current_config_json();
    }
}
```

### Server Integration

```cpp
// In plugin_manager.cpp

bool PluginManager::load_plugin(const std::string& plugin_id, ...) {
    // ... existing load logic ...
    
    // Create state directory
    std::string state_dir = get_plugin_state_dir(plugin_id);
    std::filesystem::create_directories(state_dir);
    
    // Call on_load if it exists
    auto on_load_func = plugin_loader_->get_on_load_function(plugin_id);
    if (on_load_func) {
        on_load_func(state_dir.c_str());
    }
    
    // ... rest of load logic ...
}

void PluginManager::save_all_states() {
    for (const auto& plugin_id : plugin_loader_->list_plugins()) {
        auto save_func = plugin_loader_->get_save_state_function(plugin_id);
        if (save_func) {
            std::string state_dir = get_plugin_state_dir(plugin_id);
            save_func(state_dir.c_str());
        }
    }
}

// Periodic save (called from server main loop every 60s)
```

---

## 4. Extended Plugin Context

### Purpose
Provide additional metadata to plugins for advanced queries and admin commands.

### Additions to Context JSON

```json
{
  "sender": {
    "client_id": "client-abc123",
    "display_name": "Alice",
    "socket_fd": 4,
    "joined_at": "2025-10-22T10:30:00Z",  // NEW
    "ip_address": "192.168.1.100",         // NEW (admin only)
    "name_history": [                      // NEW
      {"name": "Alice", "changed_at": "2025-10-22T10:30:00Z"},
      {"name": "Alice123", "changed_at": "2025-10-22T11:00:00Z"}
    ]
  },
  "users": [
    {
      "client_id": "client-xyz",
      "display_name": "Bob",
      "joined_at": "2025-10-22T09:00:00Z",  // NEW
      "is_admin": false,                     // NEW
      "metadata": {                          // NEW - extensible
        "color": "#00ff00",
        "language": "en"
      }
    }
  ],
  "request_metadata": {
    "is_admin_request": false,  // NEW - set based on authentication
    "request_ip": "192.168.1.100"  // NEW (for logging)
  },
  "server_stats": {
    "connected_users": 5,
    "total_messages": 1000,
    "broadcast_messages": 800,
    "private_messages": 200,
    "uptime_seconds": 3600  // NEW
  }
}
```

### Server Changes

**ClientInfo Structure** (`client_registry.h`):

```cpp
struct ClientInfo {
    int socket_fd;
    std::string client_id;
    std::string display_name;
    bool registered;
    std::chrono::system_clock::time_point joined_at;  // NEW
    std::string ip_address;  // NEW
    std::vector<std::pair<std::string, std::chrono::system_clock::time_point>> name_history;  // NEW
    std::unordered_map<std::string, std::string> metadata;  // NEW - extensible key-value
};
```

**build_plugin_context()** updates in `message_router.cpp`.

---

## 5. Security Considerations

### Admin-Only Data

Sensitive data (IP addresses, admin operations) should only be available to **admin plugins**.

**Admin Plugin Marker**:

```json
// In manifest.json
{
  "name": "Admin Tools",
  "version": "1.0.0",
  "requires_admin": true,  // NEW field
  "commands": [...]
}
```

**Server Validation**:

```cpp
// Only include IP addresses if plugin is admin
if (plugin->requires_admin) {
    context << ",\"ip_address\":\"" << client->ip_address << "\"";
}
```

### Message Sending Rate Limits

Prevent plugins from spamming:

```cpp
// Track messages sent per plugin per second
std::unordered_map<std::string, std::vector<std::chrono::steady_clock::time_point>> send_history_;

void send_message_callback(const char* target_id, const char* message_json, const char* plugin_id) {
    // Rate limit: max 10 messages per second per plugin
    auto now = std::chrono::steady_clock::now();
    auto& history = send_history_[plugin_id];
    
    // Remove old entries (>1 second old)
    history.erase(
        std::remove_if(history.begin(), history.end(),
            [now](const auto& t) { return (now - t) > std::chrono::seconds(1); }),
        history.end()
    );
    
    if (history.size() >= 10) {
        // Rate limit exceeded
        return;
    }
    
    history.push_back(now);
    
    // Send message...
}
```

---

## 6. Implementation Priority

### Phase 1: Message Transformation Hooks
- **Impact**: Enables 10 commands immediately
- **Effort**: Medium
- **Files**: `plugin_loader.h/cpp`, `message_router.cpp`

### Phase 2: Message Sending API
- **Impact**: Enables 2 commands + notification features
- **Effort**: Medium
- **Files**: `plugin_loader.h/cpp`, `message_router.cpp`

### Phase 3: Plugin State Persistence
- **Impact**: Quality of life for persistent plugins
- **Effort**: Low
- **Files**: `plugin_manager.cpp`

### Phase 4: Extended Context
- **Impact**: Enables admin/query commands
- **Effort**: Low-Medium
- **Files**: `client_registry.h/cpp`, `message_router.cpp`

---

## 7. Example Plugin: Uppercase Transform

```cpp
// uppercase-plugin.cpp
#include <string>
#include <algorithm>
#include <cctype>

extern "C" __attribute__((visibility("default")))
const char* transform_message(const char* context_json) {
    // Parse context
    std::string ctx(context_json);
    std::string content = extract_string(ctx, "content");
    
    // Transform to uppercase
    std::transform(content.begin(), content.end(), content.begin(), ::toupper);
    
    // Return result (static buffer, valid until next call)
    static std::string result;
    result = "{\"action\":\"transform\",\"content\":\"" + escape_json(content) + "\"}";
    return result.c_str();
}
```

**Manifest** (`manifest.json`):

```json
{
  "name": "Uppercase Transform",
  "version": "1.0.0",
  "has_transform": true,
  "commands": []
}
```

---

## Summary

This API design enables plugins to:

- ✅ Transform messages in real-time (10+ commands)
- ✅ Send notifications and multi-recipient messages (2+ commands)
- ✅ Persist configuration across restarts (5+ commands improved)
- ✅ Access join times, IPs, and metadata (3+ commands)
- ✅ Implement **100% of the 56 specified commands**

Next steps: Implement each extension in order of priority.

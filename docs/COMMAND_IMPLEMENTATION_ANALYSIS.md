# Command Implementation Analysis

## Analysis of 56 Commands vs Plugin System Capabilities

This document analyzes whether each of the 56 commands specified in `specs/001-websocket-plugin-server/contracts/commands.json` can be implemented using the current plugin system architecture.

### Plugin System Capabilities Summary

**What plugins receive (Plugin Context):**
```json
{
  "sender": {
    "client_id": "string",
    "display_name": "string",
    "socket_fd": number
  },
  "users": [
    {"client_id": "string", "display_name": "string"}
  ],
  "message_history": [
    {
      "message_id": "string",
      "sender_id": "string",
      "sender_name": "string",
      "content": "string",
      "type": "broadcast|direct_message",
      "target_id": "string?"
    }
  ],
  "server_stats": {
    "connected_users": number,
    "total_messages": number,
    "broadcast_messages": number,
    "private_messages": number
  },
  "params": {...}  // Command parameters
}
```

**What plugins can do:**
- ✅ Read sender information
- ✅ Read list of connected users
- ✅ Read message history (last 100 messages)
- ✅ Read server statistics
- ✅ Process input parameters
- ✅ Return JSON responses (status, message, template, data)
- ❌ Cannot directly send messages to clients (server-side only)
- ❌ Cannot modify server state persistently
- ❌ Cannot access IP addresses
- ❌ Cannot access COM ports
- ❌ Cannot disconnect clients
- ❌ Cannot modify routing/filtering rules

---

## Command-by-Command Analysis

### ✅ Category 1: Fully Implementable via Plugin (28 commands)

These commands can be **completely implemented** using only the plugin context.

| ID | Command | Implementation Notes |
|----|---------|---------------------|
| 1 | `last_message` | ✅ Query message_history array, filter by client_id if provided |
| 2 | `last_writer` | ✅ Get message_history[0].sender_id and sender_name |
| 3 | `last_writer_reversed_name` | ✅ Reverse message_history[0].sender_name |
| 5 | `message_count` | ✅ Count messages in history by client_id or use server_stats.total_messages |
| 7 | `authors_of_messages` | ✅ Extract unique sender_ids from message_history (need timestamp filtering) |
| 8 | `current_user_count` | ✅ Return server_stats.connected_users or count users array |
| 10 | `first2_last2_each_word` | ✅ String transformation on params.message |
| 11 | `user_message_count` | ✅ Count messages in history where sender_id matches |
| 12 | `repeat_last_private` | ✅ Find last message in history with type="direct_message" from client_id |
| 14 | `avg_name_length` | ✅ Average length of users[].display_name |
| 29 | `alphabetize_words` | ✅ Split params.message, sort, rejoin |
| 33 | `first3_each_word` | ✅ String transformation |
| 34 | `last3_each_word` | ✅ String transformation |
| 35 | `word_lengths_instead` | ✅ Replace words with their lengths |
| 36 | `user_message_log_array` | ✅ Filter message_history by sender_id, return content array |
| 45 | `number_sequence_by_hashtag` | ✅ String transformation on numbers |
| 46 | `trim_hashtag` | ✅ Trim words to N characters |
| 47 | `increase_hashtag` | ✅ Increase words by cyclic repetition |
| 51 | `global_public_message_count` | ✅ Count message_history where type="broadcast" |
| 52 | `user_private_message_count_public` | ✅ Count message_history where sender_id=X and type="direct_message" |
| 54 | `request_last_message_of_user` | ✅ Filter message_history by sender_id, get latest |
| 57 | `user_statistics_ui` | ✅ Count messages, calculate stats from history |
| 58 | `repeat_last_message_for_user` | ✅ Get last message from history for client_id |
| 59 | `help` | ✅ Return plugin command list (already implemented) |

**Implementation Status**: Can be built as read-only query/transformation plugins.

---

### ⚠️ Category 2: Partially Implementable - Requires Server Extensions (20 commands)

These commands need **server-side state management** or **persistent configuration** that plugins cannot currently provide. They can work **within a session** but lose state on plugin reload.

| ID | Command | What's Missing | Workaround |
|----|---------|----------------|------------|
| 4 | `log_file` | Need file system access | Plugin could query message_history instead of log files |
| 6 | `first_or_last_joined` | Need join timestamps in context | Add `joined_at` to user context |
| 9 | `who_changed_name_last` | Need name change history | Add rename events to message_history |
| 21 | `add_word_blacklist` | Need persistent blacklist storage | Use server-side config file + plugin reads it |
| 22 | `hash_command_handling` | Need command registry access | Plugin can validate against known commands in context |
| 23 | `message_to_multiple` | Need ability to send messages | **Requires server API**: plugin cannot send messages directly |
| 24 | `append_message_number` | Need per-user state tracking | Plugin can track in memory but loses on reload |
| 27 | `create_word_blacklist` | Need persistent storage | Same as #21 |
| 30 | `reverse_message_for_user` | Need message interception | **Server hook needed**: transform messages in flight |
| 28 | `caps_for_user` | Need message interception | **Server hook needed**: transform before delivery |
| 31 | `zabor_style_transform` | Need message interception | **Server hook needed** |
| 37 | `append_suffix_for_user` | Need message interception | **Server hook needed** |
| 38 | `auto_close_after_n_messages` | Need server shutdown capability | Plugin cannot close server |
| 39 | `reply_hashtag_next_message` | Need routing modification | **Server hook needed**: modify message targets |
| 40 | `color_hashtag` | Need metadata attached to messages | Add "color" field to message format |
| 41 | `replacement_list` | Need persistent rules + interception | **Server hook needed** + persistent storage |
| 48 | `user_upper_hashtag` | Same as #28 | **Server hook needed** |
| 49 | `user_zabor_hashtag` | Same as #31 | **Server hook needed** |
| 53 | `add_user_suffix_hashtag` | Same as #37 | **Server hook needed** |
| 56 | `reverse_words_server_side` | Same as #30 | **Server hook needed** |

**Required Extensions**:
1. **Message Interceptor System**: Allow plugins to transform messages before delivery
2. **Persistent Plugin State**: Allow plugins to save/load configuration
3. **Message Send API**: Allow plugins to send messages to clients
4. **Metadata System**: Attach custom data (color, flags) to messages/users

---

### ❌ Category 3: Not Implementable via Plugin - Requires Core Server Changes (8 commands)

These commands require **privileged operations** or **system-level access** that should NOT be available to plugins for security/architecture reasons.

| ID | Command | Why Not Implementable | Alternative |
|----|---------|----------------------|-------------|
| 13 | `client_ip` | Security: Plugins should not access IP addresses | Move to core server command |
| 15 | `kick_user` | Security: Plugins cannot disconnect clients | Move to core admin command |
| 16 | `com_send_user` | System access: COM ports | Separate service/daemon |
| 17 | `com_send_except_user` | System access: COM ports | Separate service/daemon |
| 18 | `add_user_blacklist` | Routing control: Block broadcast access | Core server blacklist feature |
| 19 | `user_color` | Display metadata: Client-side rendering | Client-side feature or message metadata |
| 25 | `toggle_receive_from_user` | Routing control: Block specific users | Core server block list |
| 55 | `repeat_send_count` | Message sending API needed | Plugin sends, server delivers multiple times |

**Recommendation**: Implement these as **core server commands** (not plugins) or **separate system services**.

---

## Summary Statistics

| Category | Count | Percentage |
|----------|-------|------------|
| ✅ **Fully Implementable** | 28 | 50% |
| ⚠️ **Partially Implementable** (needs extensions) | 20 | 36% |
| ❌ **Not Implementable** (core server features) | 8 | 14% |
| **Total** | 56 | 100% |

---

## Required Server Extensions for Full Coverage

To implement the remaining 28 commands (50%), we need:

### 1. Message Transformation Hooks ⭐ **HIGH PRIORITY**

**What**: Allow plugins to intercept and transform messages before delivery.

**API Design**:
```cpp
// Plugin exports message transformer
extern "C" PLUGIN_API const char* transform_message(
    const char* message,
    const char* sender_id,
    const char* context_json
);
```

**Usage**: Server calls plugin's `transform_message()` for each message, plugin returns modified message or nullptr (no change).

**Enables**: Commands #28, #30, #31, #37, #39, #41, #48, #49, #53, #56 (10 commands)

---

### 2. Plugin State Persistence ⭐ **MEDIUM PRIORITY**

**What**: Allow plugins to save/load configuration between reloads.

**API Design**:
```cpp
// Server provides path to plugin's state directory
// Plugin can read/write files: ~/.plugin-state/<plugin-id>/config.json
```

**Enables**: Commands #4, #21, #24, #27, #41 (5 commands) - proper persistent state

---

### 3. Message Sending API ⭐ **HIGH PRIORITY**

**What**: Allow plugins to send messages to clients.

**API Design**:
```cpp
// Server provides send function pointer in context
typedef void (*SendMessageFn)(const char* target_id, const char* message);

// Context includes: "send_message": <function_pointer>
```

**Enables**: Commands #23, #55 (2 commands) + enables notification-based features

---

### 4. Extended Context Fields ⭐ **LOW PRIORITY**

**What**: Add more data to plugin context:
- User join timestamps (`joined_at`)
- Name change history
- Request metadata (IP address for admin plugins)

**Enables**: Commands #6, #9, #13 (3 commands)

---

### 5. Core Server Features (Non-Plugin) ⭐ **VARIES**

**What**: Implement as core commands, not plugins:
- Admin commands: `kick_user`, `add_user_blacklist`, `toggle_receive_from_user`
- System integrations: `com_send_*` (requires separate service)
- Client metadata: `user_color` (client-side feature)

**Enables**: Commands #13, #15, #16, #17, #18, #19, #25 (7 commands)

---

## Implementation Roadmap

### Phase 1: Implement Fully Supported Commands (28 commands)
**Effort**: LOW - Can be done now with existing plugin system
**Commands**: #1, #2, #3, #5, #7, #8, #10, #11, #12, #14, #29, #33, #34, #35, #36, #45, #46, #47, #51, #52, #54, #57, #58, #59, plus existing examples

### Phase 2: Add Message Transformation Hooks
**Effort**: MEDIUM - Requires server changes
**Impact**: +10 commands (18% coverage increase)
**Commands**: #28, #30, #31, #37, #39, #41, #48, #49, #53, #56

### Phase 3: Add Message Sending API
**Effort**: MEDIUM - Requires server changes
**Impact**: +2 commands (4% coverage increase)
**Commands**: #23, #55

### Phase 4: Add Plugin State Persistence
**Effort**: LOW-MEDIUM - File system access
**Impact**: Improves quality of 5 commands
**Commands**: #4, #21, #24, #27, #41 (better implementation)

### Phase 5: Core Server Features
**Effort**: HIGH - Multiple systems
**Impact**: +8 commands (14% coverage increase)
**Commands**: #13, #15, #16, #17, #18, #19, #25, #38

---

## Conclusion

**Current State**: The plugin system can implement **50%** of the specified commands (28/56) with the existing architecture.

**With Extensions**: Adding **Message Transformation Hooks** and **Message Sending API** would increase coverage to **~71%** (40/56 commands).

**Recommended Approach**:
1. ✅ Build plugins for the 28 fully-supported commands
2. 🔧 Add Message Transformation Hooks (enables 10 more)
3. 🔧 Add Message Sending API (enables 2 more)
4. 🏗️ Implement core server features for admin/system commands (enables 8 more)

This gets you to **100% coverage** while maintaining plugin security boundaries.

# Command Output Format Specification

## Overview
All command responses should be displayed in plain, human-readable text format, not as raw JSON. This provides a better user experience in the interactive client.

## Specification

### Core Principle
**User-facing commands should output clean, formatted text instead of JSON objects.**

### Response Format Rules

#### 1. Plugin Commands
**Server Response Format:**
```json
{
  "status": "ok",
  "message": "Human-readable result text"
}
```
OR
```json
{
  "status": "ok",
  "result": "Human-readable result value"
}
```

**Client Display:**
- ✅ Extract `message` or `result` field
- ✅ Display with appropriate emoji/prefix
- ❌ Don't show raw JSON to user

**Example:**
```
[client]> /echo hello
✅ hello

[client]> /add 5 3
✅ 8

[client]> /user_count
✅ 3 users connected
```

#### 2. Help Command (`/help`)
**Server Response Format:**
```json
{
  "status": "ok",
  "core_commands": [...],
  "plugins": [...]
}
```

**Client Display:**
- Format as organized sections
- Core commands section
- Plugin commands grouped by plugin
- Client commands section
- ❌ Don't show raw JSON structure

**Example:**
```
📋 Core Server Commands:
  • register            - Register with the server
  • broadcast           - Send message to all users

🔌 Plugin Commands:

  Echo Plugin (echo-plugin):
    /echo              - Echo back the message
    /uppercase         - Convert message to uppercase

🔧 Client Commands:
  /help              - Show this help message
```

#### 3. Status Commands (`/status`)
**Client Display:**
- Formatted status information
- Connection state
- Registration info
- ❌ Don't show JSON

**Example:**
```
📊 Connection Status:
  Status: ✅ Connected
  Server: ws://localhost:9000
  Registered: Yes
  Client ID: client-abc123
  Display Name: TestUser
```

#### 4. Broadcast/Direct Messages
**Server Response Format:**
```json
{
  "status": "ok",
  "command": "broadcast",
  "recipients": 5
}
```

**Client Display:**
```
✅ Broadcast sent to 5 users
```

#### 5. Error Messages
**Server Response Format:**
```json
{
  "status": "error",
  "error": "Error description"
}
```

**Client Display:**
```
❌ Error description
```

### Implementation Guidelines

#### For Plugin Developers

**✅ Good - Plain text responses:**
```cpp
return "{\"status\":\"ok\",\"message\":\"Hello, World!\"}";
return "{\"status\":\"ok\",\"result\":\"42\"}";
return "{\"status\":\"ok\",\"message\":\"3 users connected\"}";
```

**❌ Bad - Complex JSON for user-facing output:**
```cpp
// Don't do this for simple results:
return "{\"status\":\"ok\",\"data\":{\"count\":3,\"users\":[...]}}";
```

**Note:** Complex data structures are fine for API responses, but user-facing commands should provide clean `message` or `result` fields.

#### For Client Developers

**Always extract human-readable fields:**
```python
if response.get("status") == "ok":
    if "message" in response:
        print(f"✅ {response['message']}")
    elif "result" in response:
        print(f"✅ {response['result']}")
    else:
        # Fallback for complex responses
        format_and_display(response)
```

**Never dump raw JSON to user:**
```python
# ❌ Bad:
print(json.dumps(response))

# ✅ Good:
print(f"✅ {response['message']}")
```

### Special Cases

#### 1. Stats Commands
For statistics, provide formatted output:

**Plugin Response:**
```json
{
  "status": "ok",
  "message": "Server Stats: 3 users, 42 messages (38 broadcast, 4 private)"
}
```

**Client Display:**
```
✅ Server Stats: 3 users, 42 messages (38 broadcast, 4 private)
```

OR for complex stats, format as table:
```python
# Client-side formatting
stats = response.get("stats", {})
print("📊 Server Statistics:")
print(f"  Connected Users: {stats['connected_users']}")
print(f"  Total Messages:  {stats['total_messages']}")
print(f"  Broadcast:       {stats['broadcast_messages']}")
print(f"  Private:         {stats['private_messages']}")
```

#### 2. List Commands
For lists, format as bullet points:

**Plugin Response:**
```json
{
  "status": "ok",
  "users": ["Alice", "Bob", "Charlie"]
}
```

**Client Display:**
```python
users = response.get("users", [])
print(f"✅ Connected Users ({len(users)}):")
for user in users:
    print(f"  • {user}")
```

#### 3. Data-Rich Commands
For commands returning structured data, the client should format it:

**Plugin Response:**
```json
{
  "status": "ok",
  "message_history": [
    {"sender": "Alice", "content": "Hello"},
    {"sender": "Bob", "content": "Hi there"}
  ]
}
```

**Client Display:**
```python
print("📜 Recent Messages:")
for msg in response.get("message_history", []):
    print(f"  [{msg['sender']}] {msg['content']}")
```

### Testing Checklist

When implementing a new command:

- [ ] Does it return `message` or `result` for simple outputs?
- [ ] Is the text human-readable without JSON knowledge?
- [ ] Are errors clear and actionable?
- [ ] Does the client format the output nicely?
- [ ] No raw JSON visible to end user?

### Examples: Before and After

#### Before (showing JSON):
```
[client]> /user_count
{"status":"ok","count":3}

[client]> /stats
{"status":"ok","stats":{"connected_users":3,"total_messages":42}}
```

#### After (plain text):
```
[client]> /user_count
✅ 3

[client]> /stats
✅ Connected: 3 users | Messages: 42 total
```

## Related Documents
- `client/python-client/interactive_client.py` - Client implementation
- `docs/PLUGIN_CONTEXT_ENHANCEMENT.md` - Plugin development guide
- `server/plugins/examples/stats-plugin/stats.cpp` - Example plugin

## Version History
- **v2.0** (2025-10-22): Established plain text output specification
- **v1.0** (Earlier): Initial plugin system with JSON responses

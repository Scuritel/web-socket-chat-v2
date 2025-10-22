# Plugin Development Guide

## Overview
The WebSocket Chat server supports dynamic plugin loading via shared libraries (.so/.dll). Plugins can add custom commands that clients invoke via WebSocket connections.

## ⚠️ Important Development Workflow Note

**Terminal Session Management**: When running the server in the background (`isBackground=true`), executing additional terminal commands in the same session will cause the server process to terminate. 

**Best Practice**: 
- Start the server in a dedicated terminal session
- Use a separate terminal session for build commands, file operations, etc.
- If you need to run commands after starting the server, you must restart the server afterward

**Example**:
```powershell
# Terminal 1: Start and keep server running
.\socket-server.exe --port 9000

# Terminal 2: Build plugins, run tests, etc.
cd plugins/my-plugin
cmake .. && make
```

## Quick Start

### 1. Create Plugin
```cpp
// myplugin.cpp
#include <string>

extern "C" {
    std::string cmd_hello(const std::string& context) {
        return "{\"status\":\"success\",\"message\":\"Hello from plugin!\"}";
    }
}
```

### 2. Create Manifest
```json
{
  "plugin_id": "myplugin",
  "plugin_name": "My Plugin",
  "version": "1.0.0",
  "description": "Example plugin",
  "commands": [
    {
      "name": "hello",
      "description": "Says hello"
    }
  ]
}
```

### 3. Build Plugin
```bash
g++ -shared -fPIC -o libmyplugin.so myplugin.cpp
```

### 4. Upload Plugin
```bash
curl -X POST http://localhost:3000/api/plugins/upload \
  -F "plugin=@libmyplugin.so" \
  -F "manifest=@manifest.json"
```

### 5. Enable Plugin
```bash
curl -X POST http://localhost:3000/api/plugins/myplugin/enable
```

### 6. Invoke Command
Connect via WebSocket and send:
```json
{
  "command": "plugin_command",
  "plugin_id": "myplugin",
  "plugin_command": "hello",
  "params": {}
}
```

---

## Plugin Interface

### Function Signature
```cpp
typedef std::string (*PluginCommandFunc)(const std::string& context);
```

**Convention**: Functions must be named `cmd_<command_name>` and exported with `extern "C"`.

### Input Format
The `context` parameter is a JSON string containing:
```json
{
  "client_id": "user123",
  "params": {...}
}
```

### Output Format
Return a JSON string:
```json
{
  "status": "success",
  "result": "..."
}
```

Or for errors:
```json
{
  "status": "error",
  "error": "Error message"
}
```

---

## Manifest Schema

```json
{
  "plugin_id": "unique-id",          // Required: lowercase-with-dashes
  "plugin_name": "Display Name",     // Required
  "version": "1.0.0",                // Required: semver
  "description": "What it does",     // Required
  "author": "Your Name",             // Optional
  "commands": [                      // Required: at least one
    {
      "name": "command_name",        // Required: matches cmd_* function
      "description": "What it does", // Required
      "parameters": {                // Optional: JSON Schema
        "type": "object",
        "properties": {
          "message": {"type": "string"}
        }
      }
    }
  ]
}
```

---

## Build Configuration

### Using CMake (Recommended)

**CMakeLists.txt:**
```cmake
cmake_minimum_required(VERSION 3.15)
project(myplugin)

set(CMAKE_CXX_STANDARD 17)

add_library(myplugin SHARED
    myplugin.cpp
)
```

**Build:**
```bash
mkdir build && cd build
cmake .. -G "Unix Makefiles"
make
```

### Using g++ Directly
```bash
g++ -std=c++17 -shared -fPIC -o libmyplugin.so myplugin.cpp
```

---

## Example Plugins

### Echo Plugin
Location: `server/libraries/examples/echo-plugin/`

Demonstrates:
- Multiple commands in one plugin
- Simple JSON parsing
- String manipulation

Commands:
- `echo` - Returns input as-is
- `uppercase` - Converts to uppercase
- `reverse` - Reverses string

See `server/libraries/examples/echo-plugin/README.md` for details.

---

## API Reference

### Upload Plugin
```
POST /api/plugins/upload
Content-Type: multipart/form-data

Fields:
  plugin: .so/.dll file
  manifest: manifest.json file

Response: 200 OK
{
  "status": "success",
  "plugin_id": "myplugin"
}
```

### List Plugins
```
GET /api/plugins

Response: 200 OK
{
  "plugins": [
    {
      "plugin_id": "myplugin",
      "name": "My Plugin",
      "version": "1.0.0",
      "enabled": false
    }
  ]
}
```

### Enable Plugin
```
POST /api/plugins/:pluginId/enable

Response: 200 OK
{
  "status": "success",
  "message": "Plugin enabled"
}
```

### Disable Plugin
```
POST /api/plugins/:pluginId/disable

Response: 200 OK
{
  "status": "success",
  "message": "Plugin disabled"
}
```

### Remove Plugin
```
DELETE /api/plugins/:pluginId

Response: 200 OK
{
  "status": "success",
  "message": "Plugin removed"
}
```

---

## WebSocket Command Format

### Invoke Plugin Command
```json
{
  "command": "plugin_command",
  "plugin_id": "myplugin",
  "plugin_command": "hello",
  "params": {
    "message": "Hello world"
  }
}
```

### Response
```json
{
  "status": "success",
  "result": "..."
}
```

---

## Best Practices

### 1. Error Handling
Always return valid JSON, even on errors:
```cpp
try {
    // your code
    return "{\"status\":\"success\",\"result\":\"...\"}";
} catch (const std::exception& e) {
    return "{\"status\":\"error\",\"error\":\"" + std::string(e.what()) + "\"}";
}
```

### 2. Input Validation
Parse and validate input parameters:
```cpp
std::string cmd_process(const std::string& context) {
    // Extract "message" field
    size_t msg_pos = context.find("\"message\"");
    if (msg_pos == std::string::npos) {
        return "{\"status\":\"error\",\"error\":\"Missing message parameter\"}";
    }
    // ... parse and process
}
```

### 3. Keep It Simple
- Avoid long-running operations (no timeout yet)
- Don't spawn threads
- Don't maintain global state across invocations
- Return quickly

### 4. Testing
Test your plugin before uploading:
```cpp
// test.cpp
#include "myplugin.cpp"
int main() {
    std::string result = cmd_hello("{\"params\":{}}");
    std::cout << result << std::endl;
}
```

---

## Security Considerations

⚠️ **Current Limitations**:
- No plugin sandboxing (runs in server process)
- No signature verification
- No timeout enforcement
- Full server privileges

**Recommendations**:
- Only load trusted plugins
- Review plugin code before uploading
- Test plugins in development environment
- Monitor server logs for crashes

---

## Troubleshooting

### Plugin fails to load
- **Check function names**: Must be `cmd_<command_name>`
- **Check symbol export**: Use `extern "C"` and `-fPIC`
- **Check dependencies**: Plugin must not depend on external libraries
- **Check manifest**: Must match command names exactly

### Plugin command not found
- Verify plugin is enabled
- Check plugin_id matches manifest
- Check command name matches manifest

### Plugin crashes server
- Add try-catch in your plugin code
- Check for null pointer dereferences
- Validate all inputs before processing

### View server logs
```bash
# C++ server logs
./socket-server.exe --port 9000

# Web server logs
cd server/web && npm start
```

---

## Advanced Topics

### Multiple Commands
Add multiple `cmd_*` functions:
```cpp
extern "C" {
    std::string cmd_hello(const std::string& ctx) { ... }
    std::string cmd_goodbye(const std::string& ctx) { ... }
    std::string cmd_status(const std::string& ctx) { ... }
}
```

### JSON Parsing (Robust)
For production plugins, use a JSON library:
```cpp
#include <nlohmann/json.hpp>
using json = nlohmann::json;

std::string cmd_process(const std::string& context) {
    auto j = json::parse(context);
    std::string message = j["params"]["message"];
    // process...
    return json{{"status", "success"}, {"result", result}}.dump();
}
```

### Plugin State
Use static variables for state (not recommended):
```cpp
static int call_count = 0;

std::string cmd_counter(const std::string& ctx) {
    call_count++;
    return "{\"status\":\"success\",\"count\":" + std::to_string(call_count) + "}";
}
```

---

## Resources

- **Example Plugin**: `server/libraries/examples/echo-plugin/`
- **Manifest Schema**: `specs/001-websocket-plugin-server/contracts/manifest_schema.json`
- **API Documentation**: `specs/001-websocket-plugin-server/contracts/openapi.yaml`
- **Integration Test**: `server/socket/tests/plugin_integration_test.py`

---

## Support

For issues or questions:
1. Check server logs for error messages
2. Review the echo plugin example
3. Validate manifest against schema
4. Test plugin in isolation before uploading

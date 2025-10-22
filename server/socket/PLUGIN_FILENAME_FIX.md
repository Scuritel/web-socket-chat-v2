# Plugin Filename Detection Fix

## Issue
The C++ WebSocket server wasn't detecting enabled plugins. After uploading and enabling a plugin via the web interface, the server logs didn't show "Loading plugin: echo-plugin".

## Root Cause
**Filename Mismatch**: The web interface saves uploaded plugins as:
- `plugin.so` (Linux)
- `plugin.dll` (Windows)

But the C++ plugin manager was only looking for:
- `lib<plugin-id>.so` (e.g., `libecho-plugin.so`)
- `cyg<plugin-id>.dll` (e.g., `cygecho-plugin.dll`)

The uploaded files were never found, so plugins couldn't load.

## Directory Structure

### After Upload (via web interface):
```
server/plugins/echo-plugin/
├── plugin.so          ← Uploaded plugin binary
├── manifest.json      ← Plugin metadata
├── metadata.json      ← Upload metadata
└── .enabled           ← Enable flag (created when enabled)
```

### What C++ Server Expected:
```
server/plugins/echo-plugin/
└── libecho-plugin.so  ← Looking for this (doesn't exist!)
```

## Fix Applied

### Updated Plugin Manager
**File**: `server/socket/src/plugin_manager.cpp` (lines 75-115)

**Before** - Only checked 2 naming patterns:
```cpp
// Try: lib<plugin-id>.so
std::string test_path = plugin_path + ext;
if (fs::exists(test_path)) { ... }

// Try: cyg<plugin-id>.dll
test_path = entry.path().string() + "/cyg" + plugin_id + ext;
if (fs::exists(test_path)) { ... }
```

**After** - Now checks 3 naming patterns:
```cpp
// 1. Try: lib<plugin-id>.so
std::string test_path = plugin_path + ext;
if (fs::exists(test_path)) { ... }

// 2. Try: cyg<plugin-id>.dll (Cygwin)
test_path = entry.path().string() + "/cyg" + plugin_id + ext;
if (fs::exists(test_path)) { ... }

// 3. Try: plugin.so / plugin.dll (uploaded via web)
test_path = entry.path().string() + "/plugin" + ext;
if (fs::exists(test_path)) { ... }
```

### Additional Improvement
Added more verbose logging:
```cpp
std::cout << "Loading plugin: " << plugin_id << " from " << actual_plugin_path << std::endl;
```
Now shows the actual file path being loaded.

## Supported Naming Patterns

The C++ server now recognizes these filename patterns (in order):

### 1. Standard Library Naming
- `libecho-plugin.so` (Linux/macOS)
- `libecho-plugin.dll` (Windows)
- `libecho-plugin.dylib` (macOS)

### 2. Cygwin Naming
- `cygecho-plugin.so`
- `cygecho-plugin.dll`
- `cygecho-plugin.dylib`

### 3. Web Upload Naming ✅ NEW
- `plugin.so` ← What web interface uploads
- `plugin.dll` ← What web interface uploads
- `plugin.dylib`

## Testing Steps

### 1. Restart C++ Server
**IMPORTANT**: The server must be restarted to use the new code!

```powershell
# Stop the current server (Ctrl+C in terminal)
# Then restart:
cd server\socket\build
.\socket-server.exe --port 9000
```

### 2. Verify Plugin Detection
After restarting, you should see in server output:
```
Plugin manager started (monitoring ../plugins)
Loading plugin: echo-plugin from ../plugins/echo-plugin/plugin.so
✓ Plugin loaded: echo-plugin
```

### 3. Check Plugin Directory
```powershell
Get-ChildItem server\plugins\echo-plugin
```
Expected output:
```
Name          Length
----          ------
.enabled          24   ← Flag file exists
manifest.json   1901   ← Plugin metadata
metadata.json    329   ← Upload info
plugin.so      89009   ← Plugin binary ✓
```

### 4. Test Plugin Command
Use the interactive client:
```
/register TestUser
/plugin echo-plugin uppercase {"message":"hello"}
```
Expected response:
```json
{
  "status": "success",
  "result": "HELLO"
}
```

## Verification Checklist

After restarting the C++ server:

- ✅ Server logs show: `Plugin manager started (monitoring ../plugins)`
- ✅ Server logs show: `Loading plugin: echo-plugin from .../plugin.so`
- ✅ Server logs show: `✓ Plugin loaded: echo-plugin`
- ✅ No errors about "Plugin binary not found"
- ✅ Plugin commands work via WebSocket client

## Why This Happened

### Web Interface Naming
The web upload endpoint uses a generic filename for consistency:
```javascript
// server/web/src/routes/plugins.js
const pluginPath = path.join(pluginDir, `plugin${pluginExt}`);
```
This makes sense because:
- Plugin ID is in the directory name
- One plugin per directory
- Simple and predictable

### C++ Expected Library Naming
The original C++ code expected standard library naming conventions:
- Linux: `libname.so`
- Windows: `name.dll` or `cygname.dll`

### Solution
Support both conventions by checking multiple filenames!

## Related Files

- ✅ `server/socket/src/plugin_manager.cpp` - Updated to check plugin.so/plugin.dll
- ✅ `server/web/src/routes/plugins.js` - Uploads as plugin.so/plugin.dll
- ✅ `server/socket/build/socket-server.exe` - Rebuilt with new logic

## Status
- ✅ Code Fixed
- ✅ C++ Server Rebuilt
- ⚠️ **Server Restart Required**
- 📝 Ready for testing

After restarting the C++ WebSocket server, uploaded plugins should load automatically when enabled!

# Directory Rename: libraries → plugins

## ✅ Changes Completed

Successfully renamed `server/libraries/` to `server/plugins/` and updated all references.

## 📁 Directory Structure

**Before:**
```
server/
├── libraries/
│   ├── examples/
│   │   └── echo-plugin/
│   └── uploads/
```

**After:**
```
server/
├── plugins/
│   ├── examples/
│   │   └── echo-plugin/
│   └── uploads/
```

## 🔧 Files Updated

### 1. server/web/src/routes/plugins.js
Updated all path references from `libraries` to `plugins`:
- Upload directory: `../../../plugins/uploads`
- Plugin directory: `../../../plugins/${pluginId}`
- List plugins: `../../../plugins/`
- Enable/disable/delete: All use `plugins` path

**Lines changed:**
- Line 14: Upload destination
- Line 76: Plugin directory creation
- Line 128: List plugins directory
- Line 167: Get plugin details
- Line 191: Enable plugin
- Line 231: Disable plugin
- Line 278: Delete plugin

### 2. server/socket/src/server.cpp
Updated plugin manager initialization:
- Line 77: `std::string plugins_path = "../plugins";`
- Line 78: Pass `plugins_path` to PluginManager
- Line 80: Log message updated

### 3. server/socket/src/plugin_manager.h
Updated class member variable:
- `std::string plugins_path_` (was `libraries_path_`)
- Constructor parameter: `const std::string& plugins_path`
- Comment: "Scan plugins directory"

### 4. server/socket/src/plugin_manager.cpp
Updated all internal references:
- Constructor parameter
- Member variable initialization
- `should_be_enabled()`: Uses `plugins_path_`
- `scan_plugins()`: Uses `plugins_path_`

## ⚠️ Action Required

### Rebuild C++ Server
The C++ server needs to be rebuilt to apply the changes:

```bash
cd server/socket/build
cmake --build . --target socket-server
```

or on Windows with Visual Studio:
```powershell
cmake --build . --config Release --target socket-server
```

### Restart Services

After rebuilding, restart both servers:

```bash
# Terminal 1: Express backend
cd server/web
npm start

# Terminal 2: C++ WebSocket server  
cd server/socket/build
./socket-server  # or socket-server.exe on Windows
```

## ✅ Verification

To verify the changes work:

1. **Check directory exists:**
   ```powershell
   Test-Path server/plugins
   Test-Path server/plugins/examples/echo-plugin
   ```

2. **Upload a plugin through the UI**
   - It should be saved to `server/plugins/<plugin-id>/`

3. **Check C++ server logs**
   - Should show: "Plugin manager started (monitoring ../plugins)"

## 🔄 Migration Notes

- Existing plugins in old `libraries/` directory have been moved to `plugins/`
- No database changes needed (filesystem-based storage)
- The example echo-plugin is now at: `server/plugins/examples/echo-plugin/`
- Upload directory is now: `server/plugins/uploads/`

## 📝 Consistency

All references to the plugin storage directory now use "plugins" instead of "libraries" for clarity:
- More intuitive naming
- Consistent with plugin terminology throughout the project
- Avoids confusion with library dependencies

---

**Status:** ✅ Directory renamed and all code updated
**Next Step:** Rebuild C++ server and test

# Example Plugins - Update Summary

## Changes Made

The example plugins in `server/plugins/examples/` have been completely updated to be functional, production-ready examples of the WebSocket Chat plugin system.

## Updated Plugins

### 1. Echo Plugin (`echo-plugin/`)
**Purpose**: Demonstrates text manipulation

**Files Updated**:
- ✅ `echo.cpp` - Improved JSON parsing with helper function
- ✅ `CMakeLists.txt` - Added Windows/Linux platform detection and proper output naming
- ✅ `manifest.json` - Already correct
- ✅ `README.md` - Complete build instructions for Windows and Linux

**Commands**:
- `echo` - Returns input message unchanged
- `uppercase` - Converts text to UPPERCASE
- `reverse` - Reverses character order

**Code Improvements**:
- Added `extract_string()` helper function for cleaner JSON parsing
- Uses `std::transform` for proper uppercase conversion
- Better error handling

### 2. Add Plugin (`add-plugin/`)
**Purpose**: Demonstrates arithmetic operations

**Files Created/Updated**:
- ✅ `add.cpp` - Completely rewritten from WebAssembly stub to proper C++ plugin
- ✅ `CMakeLists.txt` - NEW - Complete build configuration
- ✅ `manifest.json` - NEW - Plugin metadata with command definitions
- ✅ `README.md` - NEW - Complete documentation

**Commands**:
- `add` - Adds two numbers together
- `multiply` - Multiplies two numbers

**Code Features**:
- `extract_number()` helper function for JSON number parsing
- Proper numeric operations with double precision
- JSON response formatting

## New Build Infrastructure

### Build Scripts

**PowerShell (`build-plugins.ps1`)**:
- Automatically finds all plugins with CMakeLists.txt
- Builds all or specific plugins
- Handles Windows DLL output
- Color-coded status messages
- Build summary with success/failure counts

**Bash (`build-plugins.sh`)**:
- Linux/macOS equivalent
- Same features as PowerShell version
- Handles .so library output

### General README (`README.md`)
Comprehensive guide covering:
- Plugin overview and features
- Build instructions (Windows, Linux, macOS)
- Installation via web interface
- Plugin structure requirements
- Writing custom plugins
- Troubleshooting guide

## Technical Improvements

### CMakeLists.txt Enhancements
Both plugins now have:
```cmake
# Platform-specific settings
if(WIN32)
    set_target_properties(plugin-name PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
    )
else()
    set_target_properties(plugin-name PROPERTIES
        PREFIX ""
        SUFFIX ".so"
    )
endif()
```

This ensures:
- Windows builds create `plugin-name.dll`
- Linux builds create `plugin-name.so`
- No `lib` prefix (matches plugin system expectations)

### Code Quality
All C++ code now:
- Uses `extern "C"` linkage for proper symbol export
- Follows `cmd_<command_name>` naming convention
- Implements proper JSON parsing
- Returns well-formed JSON responses
- Includes helpful comments

## How to Build

### Option 1: Build All Plugins

**Windows**:
```powershell
cd server/plugins/examples
.\build-plugins.ps1
```

**Linux/macOS**:
```bash
cd server/plugins/examples
chmod +x build-plugins.sh
./build-plugins.sh
```

### Option 2: Build Specific Plugin

**Windows**:
```powershell
.\build-plugins.ps1 -Plugin echo-plugin
```

**Linux/macOS**:
```bash
./build-plugins.sh echo-plugin
```

### Option 3: Manual Build

```bash
cd server/plugins/examples/echo-plugin
mkdir -p build && cd build
cmake ..
cmake --build . --config Release

# Windows:
copy Release\echo-plugin.dll ..\plugin.dll

# Linux/macOS:
cp echo-plugin.so ../plugin.so
```

## Installation

After building, each plugin directory will contain:
- `plugin.dll` (Windows) or `plugin.so` (Linux/macOS)
- `manifest.json`

Upload both files via the web interface at http://localhost:5173

## Testing

### Echo Plugin
```json
{
  "command": "uppercase",
  "plugin_id": "echo-plugin",
  "context": {"message": "test"}
}
```
Expected: `{"status":"success","result":"TEST"}`

### Add Plugin
```json
{
  "command": "add",
  "plugin_id": "add-plugin",
  "context": {"a": 10, "b": 5}
}
```
Expected: `{"status":"success","result":15}`

## File Structure

```
server/plugins/examples/
├── build-plugins.ps1       # Windows build script
├── build-plugins.sh        # Linux/macOS build script
├── README.md              # General documentation
├── add-plugin/
│   ├── add.cpp            # Plugin implementation
│   ├── CMakeLists.txt     # Build configuration
│   ├── manifest.json      # Plugin metadata
│   ├── README.md          # Plugin-specific docs
│   └── plugin.dll/.so     # (generated after build)
└── echo-plugin/
    ├── echo.cpp           # Plugin implementation
    ├── CMakeLists.txt     # Build configuration
    ├── manifest.json      # Plugin metadata
    ├── README.md          # Plugin-specific docs
    └── plugin.dll/.so     # (generated after build)
```

## Next Steps

1. **Rebuild C++ Server** (if not already done):
   ```bash
   cd server/socket/build
   cmake --build . --target socket-server
   ```

2. **Build Example Plugins**:
   ```bash
   cd server/plugins/examples
   ./build-plugins.ps1  # or ./build-plugins.sh
   ```

3. **Start Services**:
   - C++ WebSocket Server (port 9000)
   - Express Backend (port 3000)
   - Vite Dev Server (port 5173)

4. **Upload Plugins**:
   - Navigate to http://localhost:5173
   - Upload plugin.dll + manifest.json for each plugin
   - Enable plugins via the interface

5. **Test Commands**:
   - Send WebSocket messages with plugin commands
   - Verify responses match expected outputs

## Notes

- The build scripts require CMake 3.15+ to be installed and in PATH
- C++17 compatible compiler required (GCC 7+, Clang 5+, MSVC 2017+)
- Both plugins demonstrate different use cases (text vs numeric operations)
- All code follows the plugin system interface defined in `plugin_loader.h`

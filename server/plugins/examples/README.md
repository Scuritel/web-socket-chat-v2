# Example Plugins

This directory contains example plugins demonstrating the WebSocket Chat plugin system.

## Available Plugins

### 1. Echo Plugin
Text manipulation plugin with the following commands:
- `echo` - Returns the input message unchanged
- `uppercase` - Converts text to uppercase
- `reverse` - Reverses the message characters

### 2. Add Plugin
Arithmetic operations plugin with commands:
- `add` - Adds two numbers
- `multiply` - Multiplies two numbers

## Building All Plugins

### Windows (PowerShell)
```powershell
.\build-plugins.ps1
```

Build a specific plugin:
```powershell
.\build-plugins.ps1 -Plugin echo-plugin
```

### Linux/macOS (Bash)
```bash
chmod +x build-plugins.sh
./build-plugins.sh
```

Build a specific plugin:
```bash
./build-plugins.sh echo-plugin
```

## Building Individual Plugins

Each plugin directory contains its own `CMakeLists.txt` and `README.md` with specific build instructions.

### Example: Building echo-plugin

#### Windows
```powershell
cd echo-plugin
mkdir build -Force; cd build
cmake ..
cmake --build . --config Release
copy Release\echo-plugin.dll ..\plugin.dll
```

#### Linux/macOS
```bash
cd echo-plugin
mkdir -p build && cd build
cmake ..
cmake --build .
cp echo-plugin.so ../plugin.so
```

## Installing Plugins

After building, each plugin directory will contain:
- `plugin.dll` or `plugin.so` - The compiled plugin library
- `manifest.json` - Plugin metadata and command definitions

To install via the web interface:
1. Navigate to http://localhost:5173 (or your configured frontend URL)
2. Click "Select Plugin File" and choose the `plugin.dll` or `plugin.so` file
3. Click "Select Manifest File" and choose the `manifest.json` file
4. Click "Upload Plugin"
5. Enable the plugin through the interface

## Plugin Structure

Each plugin must follow this structure:

```
plugin-name/
├── CMakeLists.txt          # Build configuration
├── manifest.json           # Plugin metadata
├── plugin-name.cpp         # Plugin implementation
├── README.md              # Documentation
└── plugin.dll/plugin.so   # Compiled output (generated)
```

## Writing Your Own Plugin

Use these examples as templates. Key requirements:

1. **C++ Functions**: Use `extern "C"` to export command functions
2. **Naming Convention**: Commands must be named `cmd_<command_name>`
3. **Signature**: `std::string cmd_name(const std::string& context)`
4. **JSON I/O**: Accept and return JSON-formatted strings
5. **Manifest**: Define all commands with parameter schemas

See individual plugin READMEs for detailed examples.

## Troubleshooting

### Build Errors
- Ensure CMake 3.15+ is installed
- Verify C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- Check that all required build tools are in PATH

### Plugin Not Loading
- Verify manifest.json is valid JSON
- Check that command names match `cmd_<name>` pattern in C++ code
- Ensure plugin file has correct extension (.dll on Windows, .so on Linux/macOS)

### Runtime Errors
- Check server logs for detailed error messages
- Verify JSON context format matches manifest parameter schema
- Test with simple commands first (like echo)

# Add Plugin

Example arithmetic plugin for WebSocket Chat server.

## Features

- **add**: Adds two numbers together
- **multiply**: Multiplies two numbers

## Building

### Linux/macOS
```bash
mkdir -p build && cd build
cmake ..
cmake --build .
cp add-plugin.so ../plugin.so
```

### Windows
```powershell
mkdir build -Force; cd build
cmake ..
cmake --build . --config Release
copy Release\add-plugin.dll ..\plugin.dll
```

## Usage Examples

### Add Command
```json
{
  "command": "add",
  "plugin_id": "add-plugin",
  "context": {
    "a": 10,
    "b": 5
  }
}
```
Response: `{"status":"success","result":15}`

### Multiply Command
```json
{
  "command": "multiply",
  "plugin_id": "add-plugin",
  "context": {
    "a": 4,
    "b": 7
  }
}
```
Response: `{"status":"success","result":28}`

## Installation

1. Build the plugin (see above)
2. Upload via web interface:
   - Select the compiled `plugin.dll` (Windows) or `plugin.so` (Linux/macOS)
   - Select the `manifest.json` file
3. Enable the plugin through the web interface

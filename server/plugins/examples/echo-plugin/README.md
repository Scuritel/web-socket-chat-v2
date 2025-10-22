# Echo Plugin

Example text manipulation plugin for WebSocket Chat server.

## Features

- **echo**: Returns the input message as-is
- **uppercase**: Converts message to uppercase
- **reverse**: Reverses the message characters

## Building

### Linux/macOS
```bash
mkdir -p build && cd build
cmake ..
cmake --build .
cp echo-plugin.so ../plugin.so
```

### Windows
```powershell
mkdir build -Force; cd build
cmake ..
cmake --build . --config Release
copy Release\echo-plugin.dll ..\plugin.dll
```

## Usage Examples

### Echo Command
```json
{
  "command": "echo",
  "plugin_id": "echo-plugin",
  "context": {
    "message": "Hello, World!"
  }
}
```
Response: `{"status":"success","message":"Hello, World!"}`

### Uppercase Command
```json
{
  "command": "uppercase",
  "plugin_id": "echo-plugin",
  "context": {
    "message": "hello world"
  }
}
```
Response: `{"status":"success","result":"HELLO WORLD"}`

### Reverse Command
```json
{
  "command": "reverse",
  "plugin_id": "echo-plugin",
  "context": {
    "message": "WebSocket"
  }
}
```
Response: `{"status":"success","result":"tekcoSbeW"}`

## Installation

1. Build the plugin (see above)
2. Upload via web interface:
   - Select the compiled `plugin.dll` (Windows) or `plugin.so` (Linux/macOS)
   - Select the `manifest.json` file
3. Enable the plugin through the web interface

  "result": "HELLO WORLD"
}
```

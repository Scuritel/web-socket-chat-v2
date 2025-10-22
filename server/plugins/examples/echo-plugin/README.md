# Echo Plugin Example

Example plugin demonstrating the WebSocket Chat plugin interface.

## Commands

- `echo` - Returns the input context as-is
- `uppercase` - Converts message to uppercase
- `reverse` - Reverses the message

## Build

```bash
cd server/libraries/examples/echo-plugin
mkdir -p build && cd build
cmake ..
make
```

This produces `libecho-plugin.so` in the plugin directory.

## Upload

Use the web API to upload the plugin:

```bash
curl -X POST http://localhost:3000/api/plugins/upload \
  -F "plugin=@libecho-plugin.so" \
  -F "manifest=@manifest.json"
```

## Usage

After enabling the plugin, invoke commands via WebSocket:

```json
{
  "action": "plugin_command",
  "plugin_id": "echo-plugin",
  "command": "uppercase",
  "params": {
    "message": "hello world"
  }
}
```

Response:
```json
{
  "status": "success",
  "result": "HELLO WORLD"
}
```

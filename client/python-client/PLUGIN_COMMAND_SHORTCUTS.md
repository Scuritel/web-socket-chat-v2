# Plugin Command Shortcuts Specification

## Overview
The interactive client supports shortcut syntax for plugin commands, allowing users to invoke plugin commands with a simplified syntax instead of the full `/plugin <plugin_id> <command> [params]` format.

## Design Decision
**Date:** 2025-10-22  
**Decision:** Support both full plugin command syntax AND shortcut syntax for better user experience.

## Supported Syntaxes

### 1. Full Syntax (Always Supported)
```
/plugin <plugin_id> <command> <params_json>
```

**Example:**
```
/plugin echo-plugin echo {"message":"hello world"}
```

### 2. Shortcut Syntax (NEW)
```
/<command_name> <args>
```

**Examples:**
```
/echo hello world
/uppercase test message
/reverse abc123
```

## How It Works

### 1. Command Discovery
When the client connects, it:
1. Queries the management API at `http://<host>:3000/api/plugins`
2. Extracts all enabled plugins and their commands
3. Builds a mapping of `command_name` → `(plugin_id, command_name)`

### 2. Argument Parsing
When using shortcuts, arguments are intelligently parsed:

**If args is valid JSON:**
```
/echo {"message":"hello","count":5}
→ Params: {"message":"hello","count":5}
```

**If args is plain text:**
```
/echo hello world
→ Params: {"message":"hello world"}  (auto-wrapped)
```

**If no args:**
```
/echo
→ Params: {}
```

### 3. Command Execution
The shortcut is translated to:
```
{
  "command": "plugin_command",
  "plugin_id": "<discovered_plugin_id>",
  "plugin_command": "<command_name>",
  "params": "<parsed_params_json>"
}
```

## Implementation Details

### Client State
```python
self.plugin_commands = {}  # Maps command name to (plugin_id, command_name)
```

### Loading Plugin Commands
```python
async def load_plugin_commands(self):
    """Load available plugin commands from the management API"""
    # Fetches from http://<host>:3000/api/plugins
    # Builds shortcuts map for all enabled plugins
```

### Command Resolution Order
1. Check built-in commands (`/help`, `/register`, `/broadcast`, etc.)
2. Check plugin shortcuts (`/echo`, `/uppercase`, etc.)
3. If no match, show "Unknown command" error

## Examples

### Echo Plugin
**Plugin ID:** `echo-plugin`  
**Commands:** `echo`, `uppercase`, `reverse`

**Usage:**
```bash
# Full syntax
/plugin echo-plugin echo {"message":"test"}

# Shortcut syntax (plain text - auto-wrapped)
/echo test

# Shortcut syntax (JSON)
/uppercase {"message":"hello"}

# Shortcut with plain text
/reverse abc123
```

### Add Plugin
**Plugin ID:** `add-plugin`  
**Commands:** `add`, `multiply`

**Usage:**
```bash
# Full syntax
/plugin add-plugin add {"a":5,"b":3}

# Shortcut syntax (JSON required for multiple params)
/add {"a":5,"b":3}

# This would NOT work (plain text doesn't fit multiple params)
/add 5 3  # Would be wrapped as {"message":"5 3"} - WRONG!
```

## Conflict Resolution

### Command Name Collisions
If two plugins provide the same command name (e.g., both have a `list` command):
- **Last loaded wins** (based on API response order)
- Recommendation: Use unique command names in plugin manifests
- Fallback: Use full `/plugin` syntax to specify exact plugin

### Reserved Command Names
These are reserved for built-in client commands and cannot be used by plugins:
- `help`, `register`, `broadcast`, `bc`, `dm`, `direct`, `plugin`, `p`, `status`, `quit`, `exit`

If a plugin uses a reserved name, it will only be accessible via full syntax.

## Benefits

1. **Better UX:** Faster typing, feels like a natural CLI
2. **Discoverability:** `/help` shows all available shortcuts
3. **Backward Compatible:** Full syntax still works
4. **Flexible:** Supports both JSON and plain text args

## Limitations

1. **Requires Management API:** Client must be able to reach port 3000
2. **Startup Delay:** Plugin commands load after connection (minimal, async)
3. **No Auto-Refresh:** If plugins are enabled/disabled, client must be restarted
4. **Name Collisions:** Last plugin wins if command names conflict

## Future Enhancements

### Possible Improvements:
- [ ] Auto-refresh plugin commands on enable/disable events
- [ ] Smarter argument parsing (positional → JSON mapping)
- [ ] Tab completion for plugin commands
- [ ] Alias support (user-defined shortcuts)
- [ ] Namespace support (e.g., `/echo-plugin:echo` for explicit plugin)

## Testing

### Manual Test Procedure:
1. Start C++ WebSocket server with echo-plugin enabled
2. Start Express web server
3. Start interactive client: `python interactive_client.py`
4. Type `/help` → Should show plugin commands
5. Type `/echo hello` → Should return echo response
6. Type `/uppercase test` → Should return "TEST"
7. Type `/plugin echo-plugin reverse {"message":"abc"}` → Full syntax still works

### Expected Output:
```
[test]> /echo hello world
✅ Plugin response:
{
  "status": "ok",
  "message": "hello world"
}

[test]> /uppercase test
✅ Plugin response:
{
  "status": "ok",
  "result": "TEST"
}
```

## Dependencies

### Python Packages:
- `aiohttp` - For HTTP requests to management API

**Install:**
```bash
pip install aiohttp
```

### Required Services:
- WebSocket server (port 9000) - For command execution
- Management API (port 3000) - For plugin discovery

## Configuration

### Management API URL:
Currently hardcoded as `http://<host>:3000/api/plugins`

**Future:** Could be made configurable:
```python
parser.add_argument('--api-port', type=int, default=3000,
                    help='Management API port')
```

## Related Files

- `client/python-client/interactive_client.py` - Implementation
- `server/web/src/routes/plugins.js` - Plugin list API
- `client/python-client/README.md` - User documentation

## Specification Version

**Version:** 1.0.0  
**Last Updated:** 2025-10-22  
**Author:** AI Coding Agent  
**Status:** ✅ Implemented

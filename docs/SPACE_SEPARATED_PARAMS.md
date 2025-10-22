# Space-Separated Parameters Enhancement

## Overview

Enhanced the interactive WebSocket client to support natural, space-separated `key=value` parameter syntax for plugin commands, making them much easier to use than JSON format.

---

## New Parameter Syntax

### Before (JSON Format):
```bash
/echo {"message":"Hello World!"}
/add {"a":5,"b":3}
/greet {"name":"John Doe","greeting":"Hi"}
```

**Problems:**
- ❌ Requires JSON knowledge
- ❌ Easy to forget commas, quotes, braces
- ❌ Verbose and hard to type
- ❌ Not natural for CLI usage

### After (Space-Separated Format):
```bash
/echo message="Hello World!"
/add a=5 b=3
/greet name="John Doe" greeting=Hi
```

**Benefits:**
- ✅ Natural CLI syntax (like command-line arguments)
- ✅ No JSON knowledge required
- ✅ Easier to type
- ✅ Quotes only needed for spaces
- ✅ More forgiving (auto-parse)

### JSON Still Supported!

The client auto-detects format:
```bash
/echo {"message":"test"}         # JSON format - still works!
/echo message=test               # Space-separated - new format!
```

---

## Syntax Rules

### Basic Format
```
/<command> key1=value1 key2=value2 ...
```

### Simple Values (No Quotes Needed)
```bash
/echo message=hello              # Single word
/add a=5 b=3                     # Numbers
/config enabled=true             # Booleans (as strings)
```

### Values with Spaces (Quotes Required)
```bash
/echo message="Hello World!"     # Double quotes
/greet name='John Doe'           # Single quotes (both work)
```

### Multiple Parameters
```bash
/greet name="Alice" age=30 city=NYC
/calculate operation=add x=10 y=20
```

### Mixed Formats
```bash
# Some with quotes, some without
/profile name="John Doe" age=30 role=admin active=true
```

### Empty Values
```bash
/reset message=                  # Empty string
/clear                           # No parameters (empty dict)
```

---

## Implementation Details

### Parameter Parser

Added `parse_space_separated_params()` method:

```python
def parse_space_separated_params(self, params_str: str) -> dict:
    """Parse space-separated key=value pairs into a dictionary
    
    Examples:
        "message=hello world" -> {"message": "hello world"}
        "a=5 b=3" -> {"a": "5", "b": "3"}
        "name='John Doe' age=30" -> {"name": "John Doe", "age": "30"}
    """
    # State machine parser that handles:
    # - Quoted values (single and double quotes)
    # - Spaces within quotes
    # - Multiple key=value pairs
    # - Escaped characters
```

**Features:**
- State machine parser (not regex)
- Handles single and double quotes
- Preserves spaces inside quotes
- Strips quotes from output
- Returns dictionary ready for JSON encoding

### Auto-Detection Logic

```python
async def plugin_command(self, plugin_id: str, plugin_cmd: str, params: str = "{}"):
    try:
        # Try JSON first
        params_dict = json.loads(params) if params else {}
    except json.JSONDecodeError:
        # Fall back to space-separated parsing
        params_dict = self.parse_space_separated_params(params)
    
    # Convert to JSON for server
    command = {
        "command": "plugin_command",
        "plugin_id": plugin_id,
        "plugin_command": plugin_cmd,
        "params": json.dumps(params_dict)
    }
```

**Flow:**
1. Receive raw parameter string
2. Try parsing as JSON
3. If JSON parse fails → parse as space-separated
4. Convert final dict to JSON for server
5. Server receives valid JSON (no changes needed)

---

## Usage Examples

### Example 1: Simple Echo Command

**Old Way:**
```bash
[client]> /echo {"message":"Hello"}
```

**New Way:**
```bash
[client]> /echo message=Hello
```

### Example 2: Multiple Parameters

**Old Way:**
```bash
[client]> /calculate {"operation":"add","x":10,"y":20}
```

**New Way:**
```bash
[client]> /calculate operation=add x=10 y=20
```

### Example 3: String with Spaces

**Old Way:**
```bash
[client]> /greet {"name":"John Doe","greeting":"Good morning"}
```

**New Way:**
```bash
[client]> /greet name="John Doe" greeting="Good morning"
```

### Example 4: Mixed Quoted/Unquoted

**Old Way:**
```bash
[client]> /profile {"username":"alice","name":"Alice Smith","age":"30"}
```

**New Way:**
```bash
[client]> /profile username=alice name="Alice Smith" age=30
```

### Example 5: Empty Parameters

**Old Way:**
```bash
[client]> /status {}
```

**New Way:**
```bash
[client]> /status
# Or
[client]> /status message=
```

---

## Parser Implementation

### State Machine Logic

```
Input: name="John Doe" age=30

States:
1. Reading key: "name"
2. Found '=' separator
3. Found '"' → enter quote mode
4. Reading quoted value: "John Doe"
5. Found closing '"' → exit quote mode
6. Found ' ' → save pair {"name": "John Doe"}
7. Reading next key: "age"
8. Found '=' separator
9. Reading unquoted value: "30"
10. End of string → save pair {"age": "30"}

Output: {"name": "John Doe", "age": "30"}
```

### Quote Handling

**Double Quotes:**
```python
name="John Doe"  →  {"name": "John Doe"}
```

**Single Quotes:**
```python
name='John Doe'  →  {"name": "John Doe"}
```

**Escaped Quotes:**
```python
message="She said \"hello\""  →  {"message": "She said \"hello\""}
```

### Edge Cases Handled

1. **No parameters:**
   ```
   Input: ""
   Output: {}
   ```

2. **Trailing spaces:**
   ```
   Input: "name=John "
   Output: {"name": "John"}
   ```

3. **Multiple spaces:**
   ```
   Input: "name=John    age=30"
   Output: {"name": "John", "age": "30"}
   ```

4. **Empty value:**
   ```
   Input: "name="
   Output: {"name": ""}
   ```

5. **Value with equals sign:**
   ```
   Input: "formula=a=b+c"
   Output: {"formula": "a=b+c"}  # Only first = is separator
   ```

---

## Command Examples

### Echo Plugin

```bash
# Simple message
/echo message=hello

# Message with spaces
/echo message="Hello World!"

# Multi-word message
/echo message="This is a longer message"
```

### Math Plugin (Hypothetical)

```bash
# Addition
/add a=5 b=3

# Multiplication
/multiply x=10 y=20

# Complex calculation
/calculate operation=divide numerator=100 denominator=5
```

### Profile Plugin (Hypothetical)

```bash
# Create profile
/profile name="John Doe" email=john@example.com age=30 role=admin

# Update profile
/update-profile user_id=123 status=active last_login="2025-10-22 10:30"
```

### Search Plugin (Hypothetical)

```bash
# Search query
/search query="WebSocket plugin" limit=10 sort=relevance

# Advanced search
/search query="real-time messaging" category=documentation lang=en max_results=20
```

---

## Backward Compatibility

### JSON Format Still Works

All existing commands continue to work:

```bash
# Old JSON format
/echo {"message":"test"}
/add {"a":5,"b":3}
/greet {"name":"Alice"}

# New space-separated format
/echo message=test
/add a=5 b=3
/greet name=Alice
```

### Client-Side Only

- Server receives JSON (unchanged)
- No server modifications needed
- Plugin code unchanged
- Only client parsing updated

### Migration Path

1. **Phase 1:** Both formats supported (current)
2. **Phase 2:** Recommend new format in docs
3. **Phase 3:** Show examples with new format
4. **Future:** JSON format remains for complex nested objects

---

## Documentation Updates

### Help Command Output

**Updated:**
```
🔧 Client Commands:
  /help                              - Show this help message
  /register [display_name]           - Register with the server
  /broadcast <message>               - Send message to all clients
  /dm <target_id> <message>          - Send direct message
  /plugin <plugin_id> <cmd> [params] - Execute plugin command
  /<plugin_cmd> [key=value ...]      - Execute plugin command directly
  /status                            - Show connection status
  /quit                              - Disconnect and exit

📝 Examples:
  /register Alice
  /broadcast Hello everyone!
  /dm client-abc123 Private message
  /plugin echo-plugin echo message="test"
  /echo message="Hello World!"       # Direct plugin command
  /echo message=test                  # Without quotes
```

### README.md Updates

- Updated "Available Commands" section
- Changed examples from JSON to space-separated
- Added parameter syntax explanation
- Noted JSON format still supported

### Client README Updates

- New "Parameter Syntax" section
- Examples showing both formats
- Rules for quotes vs no quotes
- Multiple parameter examples

---

## Testing

### Test Cases

1. **Simple key=value:**
   ```python
   assert parse("name=John") == {"name": "John"}
   ```

2. **Multiple parameters:**
   ```python
   assert parse("a=1 b=2 c=3") == {"a": "1", "b": "2", "c": "3"}
   ```

3. **Quoted values:**
   ```python
   assert parse('name="John Doe"') == {"name": "John Doe"}
   assert parse("name='John Doe'") == {"name": "John Doe"}
   ```

4. **Mixed quotes/no quotes:**
   ```python
   assert parse('name="John" age=30') == {"name": "John", "age": "30"}
   ```

5. **Empty value:**
   ```python
   assert parse("name=") == {"name": ""}
   ```

6. **No parameters:**
   ```python
   assert parse("") == {}
   ```

7. **JSON format (fallback):**
   ```python
   assert parse('{"name":"John"}') == {"name": "John"}
   ```

### Manual Testing

```bash
# Start client
python interactive_client.py

# Register
/register Tester

# Test simple parameters
/echo message=hello
# Expected: {"status":"ok","result":"ECHO: hello"}

# Test with spaces
/echo message="Hello World"
# Expected: {"status":"ok","result":"ECHO: Hello World"}

# Test multiple parameters
/example param1=value1 param2=value2 param3="value with spaces"

# Test JSON (backward compatibility)
/echo {"message":"still works"}
# Expected: {"status":"ok","result":"ECHO: still works"}
```

---

## Comparison with Other Tools

### Git-like Syntax
```bash
git commit -m "commit message"
# Similar to:
/commit message="commit message"
```

### cURL-like Syntax
```bash
curl -X POST -d "key=value&key2=value2"
# Similar to:
/api-call key=value key2=value2
```

### SSH-like Syntax
```bash
ssh user@host -p 22
# Similar to:
/connect user=user host=host port=22
```

**Our syntax is familiar to CLI users!**

---

## Limitations

### 1. No Nested Objects

**Not Supported:**
```bash
/config settings.database.host=localhost
```

**Workaround:** Use JSON format
```bash
/config {"settings":{"database":{"host":"localhost"}}}
```

### 2. No Arrays

**Not Supported:**
```bash
/batch items=a,b,c  # Parsed as string "a,b,c"
```

**Workaround:** Use JSON format
```bash
/batch {"items":["a","b","c"]}
```

### 3. All Values Are Strings

```bash
/add a=5 b=3
# Parsed as: {"a":"5","b":"3"}  (strings, not numbers)
```

**Why:** Type information lost without JSON type hints

**Impact:** Minimal - most plugins parse strings to correct types

### 4. Special Characters

Certain characters might need quotes:
```bash
# Needs quotes
/test path="C:\Users\Name"

# Works without quotes
/test path=C:/Users/Name
```

---

## Future Enhancements

### 1. Type Hints

```bash
/add a:int=5 b:int=3
# Parse as: {"a":5,"b":3}  (integers)
```

### 2. Array Syntax

```bash
/batch items[]=a items[]=b items[]=c
# Parse as: {"items":["a","b","c"]}
```

### 3. Nested Object Syntax

```bash
/config db.host=localhost db.port=5432
# Parse as: {"db":{"host":"localhost","port":"5432"}}
```

### 4. Boolean Keywords

```bash
/toggle enabled=true disabled=false
# Parse as: {"enabled":true,"disabled":false}  (booleans)
```

### 5. Autocomplete

```bash
/echo message=[TAB]
# Shows: message="<value>"
```

---

## Summary

### What Changed

✅ **Added space-separated parameter syntax**
- `key=value` format instead of JSON
- Quotes for values with spaces
- Natural CLI-like syntax

✅ **Auto-detection**
- Tries JSON first
- Falls back to space-separated
- No format declaration needed

✅ **Backward compatible**
- JSON format still works
- No breaking changes
- Graceful migration

### User Benefits

- 🎯 **Easier to use:** Natural syntax like command-line tools
- ⚡ **Faster to type:** No brackets, braces, or JSON syntax
- 🔍 **More forgiving:** Quotes only when needed
- 📚 **Familiar:** Like git, ssh, curl commands

### Technical Benefits

- ✅ Clean state machine parser
- ✅ No regex complexity
- ✅ Handles edge cases
- ✅ Server unchanged (still receives JSON)
- ✅ 100% backward compatible

---

**Implementation Date:** 2025-10-22  
**Status:** Complete and Ready for Testing

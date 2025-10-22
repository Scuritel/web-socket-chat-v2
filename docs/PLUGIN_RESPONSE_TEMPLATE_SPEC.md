# Plugin Response Template Specification

## Version: v2.1
**Date:** October 22, 2025  
**Status:** Active Specification

## Overview

All plugin commands **MUST** return responses using a standardized template system. This allows the client to handle formatting consistently while giving plugins control over how their data is presented.

## Core Principle

**Plugins provide data + template, clients render the output.**

Instead of plugins building formatted strings, they return:
1. **Data** - The raw values/results
2. **Template** - How to format and display that data

This separation enables:
- Consistent client-side formatting
- Easy localization in the future
- Better testing (data is separate from presentation)
- Flexibility for different client types (CLI, GUI, web)

## Response Format

### Success Response Structure

```json
{
  "status": "ok",
  "template": "Display template string with {placeholders}",
  "data": {
    "key1": "value1",
    "key2": "value2"
  }
}
```

### Fields

#### `status` (required)
- **Type:** string
- **Values:** `"ok"` or `"error"`
- **Purpose:** Indicates success or failure

#### `template` (required for user-facing output)
- **Type:** string
- **Purpose:** Format string with `{placeholder}` syntax for data insertion
- **Syntax:** Use `{key}` to reference values from `data` object
- **Examples:**
  - `"👤 You are: {display_name} (ID: {client_id})"`
  - `"✅ Result: {result}"`
  - `"📊 Server Stats: {users} users | {messages} total messages"`

#### `data` (required when template is used)
- **Type:** object
- **Purpose:** Key-value pairs referenced by template placeholders
- **Rules:**
  - Keys must match template placeholders exactly
  - Values can be strings, numbers, booleans
  - Complex objects should be pre-formatted as strings

#### `message` (optional, for simple text)
- **Type:** string
- **Purpose:** Direct text output when no template needed
- **Use case:** Backward compatibility or very simple messages
- **Example:** `"No messages yet"`

### Error Response Structure

```json
{
  "status": "error",
  "error": "Human-readable error description"
}
```

## Template Syntax

### Basic Placeholder
```
Template: "Hello, {name}!"
Data: {"name": "Alice"}
Output: "Hello, Alice!"
```

### Multiple Placeholders
```
Template: "{count} users connected, {messages} messages sent"
Data: {"count": 3, "messages": 42}
Output: "3 users connected, 42 messages sent"
```

### Emojis and Formatting
```
Template: "📊 Stats: {users} users, {msgs} messages ({bc} broadcast, {pm} private)"
Data: {"users": 3, "msgs": 42, "bc": 38, "pm": 4}
Output: "📊 Stats: 3 users, 42 messages (38 broadcast, 4 private)"
```

### Conditional Text (handled by template)
```
Template: "{count} user{s} connected"
Data: {"count": 1, "s": ""}
Output: "1 user connected"

Template: "{count} user{s} connected"
Data: {"count": 3, "s": "s"}
Output: "3 users connected"
```

## Client-Side Implementation

### Template Rendering Algorithm

```python
def render_template(template: str, data: dict) -> str:
    """Render a template with data placeholders."""
    result = template
    for key, value in data.items():
        placeholder = f"{{{key}}}"
        result = result.replace(placeholder, str(value))
    return result
```

### Response Handling

```python
def handle_plugin_response(response: dict):
    """Handle plugin response with template rendering."""
    if response.get("status") == "ok":
        # Check for template-based response
        if "template" in response and "data" in response:
            template = response["template"]
            data = response["data"]
            output = render_template(template, data)
            print(f"✅ {output}")
        
        # Fallback to message field (backward compatibility)
        elif "message" in response:
            print(f"✅ {response['message']}")
        
        # Fallback to result field
        elif "result" in response:
            print(f"✅ {response['result']}")
        
        else:
            # Unknown format
            print("✅ Operation completed")
    
    elif response.get("status") == "error":
        print(f"❌ {response.get('error', 'Unknown error')}")
```

## Plugin Examples

### Example 1: User Info Command

**C++ Implementation:**
```cpp
extern "C" PLUGIN_API std::string cmd_user_info(const std::string& context) {
    std::string client_id = extract_string(context, "client_id");
    std::string display_name = extract_string(context, "display_name");
    
    if (client_id.empty()) {
        return "{\"status\":\"error\",\"error\":\"No sender information\"}";
    }
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"👤 You are: {display_name} (ID: {client_id})\",";
    response << "\"data\":{";
    response << "\"display_name\":\"" << display_name << "\",";
    response << "\"client_id\":\"" << client_id << "\"";
    response << "}}";
    
    return response.str();
}
```

**Output:**
```
✅ 👤 You are: Alice (ID: client-abc123)
```

### Example 2: Statistics Command

**C++ Implementation:**
```cpp
extern "C" PLUGIN_API std::string cmd_stats(const std::string& context) {
    int connected_users = extract_number(context, "connected_users");
    int total_messages = extract_number(context, "total_messages");
    int broadcast_messages = extract_number(context, "broadcast_messages");
    int private_messages = extract_number(context, "private_messages");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"📊 Server Stats: {users} user{user_plural} | {total} message{msg_plural} ({broadcast} broadcast, {private} private)\",";
    response << "\"data\":{";
    response << "\"users\":" << connected_users << ",";
    response << "\"user_plural\":\"" << (connected_users == 1 ? "" : "s") << "\",";
    response << "\"total\":" << total_messages << ",";
    response << "\"msg_plural\":\"" << (total_messages == 1 ? "" : "s") << "\",";
    response << "\"broadcast\":" << broadcast_messages << ",";
    response << "\"private\":" << private_messages;
    response << "}}";
    
    return response.str();
}
```

**Output:**
```
✅ 📊 Server Stats: 1 user | 0 messages (0 broadcast, 0 private)
✅ 📊 Server Stats: 3 users | 42 messages (38 broadcast, 4 private)
```

### Example 3: Simple Result

**C++ Implementation:**
```cpp
extern "C" PLUGIN_API std::string cmd_add(const std::string& context) {
    double a = extract_number(context, "a");
    double b = extract_number(context, "b");
    double result = a + b;
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{result}\",";
    response << "\"data\":{\"result\":" << result << "}}";
    
    return response.str();
}
```

**Output:**
```
✅ 8
```

### Example 4: Count with Plural

**C++ Implementation:**
```cpp
extern "C" PLUGIN_API std::string cmd_user_count(const std::string& context) {
    int user_count = count_array_items(context, "users");
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{count} user{plural} connected\",";
    response << "\"data\":{";
    response << "\"count\":" << user_count << ",";
    response << "\"plural\":\"" << (user_count == 1 ? "" : "s") << "\"";
    response << "}}";
    
    return response.str();
}
```

**Output:**
```
✅ 1 user connected
✅ 5 users connected
```

### Example 5: Simple Message (Backward Compatible)

**C++ Implementation:**
```cpp
extern "C" PLUGIN_API std::string cmd_last_message(const std::string& context) {
    // ... extract last message content ...
    
    if (content.empty()) {
        return "{\"status\":\"ok\",\"message\":\"No messages yet\"}";
    }
    
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"{content}\",";
    response << "\"data\":{\"content\":\"" << content << "\"}}";
    return response.str();
}
```

## Helper Functions

### C++ Template Response Builder

```cpp
// Helper to build template responses
std::string build_template_response(
    const std::string& template_str,
    const std::map<std::string, std::string>& data
) {
    std::ostringstream response;
    response << "{\"status\":\"ok\",";
    response << "\"template\":\"" << template_str << "\",";
    response << "\"data\":{";
    
    bool first = true;
    for (const auto& pair : data) {
        if (!first) response << ",";
        response << "\"" << pair.first << "\":\"" << pair.second << "\"";
        first = false;
    }
    
    response << "}}";
    return response.str();
}

// Usage example:
extern "C" PLUGIN_API std::string cmd_example(const std::string& context) {
    std::map<std::string, std::string> data;
    data["name"] = "Alice";
    data["count"] = "5";
    
    return build_template_response(
        "Hello {name}, you have {count} messages",
        data
    );
}
```

## Migration Guide

### From Plain Text (v2.0) to Templates (v2.1)

**Before (v2.0):**
```cpp
std::ostringstream message;
message << "👤 You are: " << display_name << " (ID: " << client_id << ")";

std::ostringstream response;
response << "{\"status\":\"ok\",\"message\":\"" << message.str() << "\"}";
return response.str();
```

**After (v2.1):**
```cpp
std::ostringstream response;
response << "{\"status\":\"ok\",";
response << "\"template\":\"👤 You are: {display_name} (ID: {client_id})\",";
response << "\"data\":{";
response << "\"display_name\":\"" << display_name << "\",";
response << "\"client_id\":\"" << client_id << "\"";
response << "}}";
return response.str();
```

**Benefits:**
- Data is separate from formatting
- Easier to test (can validate data independently)
- Client can customize formatting
- Future-proof for localization

## Backward Compatibility

Clients MUST support both formats:

1. **v2.1 Template format** (preferred):
   ```json
   {"status":"ok","template":"...","data":{...}}
   ```

2. **v2.0 Plain text format** (supported):
   ```json
   {"status":"ok","message":"..."}
   {"status":"ok","result":"..."}
   ```

Priority order for client rendering:
1. Check for `template` + `data` → Use template rendering
2. Check for `message` → Display directly
3. Check for `result` → Display directly
4. Fallback → "Operation completed"

## Validation Rules

### Plugin-Side Validation

Plugins MUST ensure:
- ✅ All template placeholders have corresponding data keys
- ✅ Data values are properly escaped for JSON
- ✅ Template strings are valid UTF-8
- ✅ No unmatched braces in template

### Client-Side Validation

Clients SHOULD:
- ✅ Check all placeholders have data values
- ✅ Log warning if placeholder not found (don't crash)
- ✅ Fall back to showing template as-is if data missing
- ✅ Sanitize output for display (escape control characters)

## Testing

### Template Rendering Tests

```python
def test_template_rendering():
    # Test basic placeholder
    assert render_template("Hello {name}", {"name": "Alice"}) == "Hello Alice"
    
    # Test multiple placeholders
    assert render_template(
        "{a} + {b} = {c}",
        {"a": 5, "b": 3, "c": 8}
    ) == "5 + 3 = 8"
    
    # Test with emojis
    assert render_template(
        "👤 {name}",
        {"name": "Bob"}
    ) == "👤 Bob"
    
    # Test missing placeholder (graceful degradation)
    assert render_template(
        "Hello {name}",
        {}
    ) == "Hello {name}"  # Keep placeholder visible
```

### Plugin Response Tests

```cpp
// Test that response is valid JSON
void test_template_response() {
    std::string response = cmd_user_info(test_context);
    
    // Parse JSON
    // Check status = "ok"
    // Check template exists
    // Check data exists
    // Check all template placeholders have data keys
}
```

## Best Practices

### DO ✅

1. **Use descriptive placeholder names:**
   ```
   ✅ "User {user_name} sent {message_count} messages"
   ❌ "User {x} sent {y} messages"
   ```

2. **Handle pluralization explicitly:**
   ```cpp
   data["plural"] = (count == 1 ? "" : "s");
   template = "{count} message{plural}";
   ```

3. **Include emojis in templates for better UX:**
   ```
   "📊 Stats: {users} users"
   "✅ Success: {message}"
   "❌ Error: {error}"
   ```

4. **Keep templates focused on presentation:**
   ```
   ✅ template: "Connected: {count} users"
   ❌ template: "SELECT * FROM users WHERE count={count}"
   ```

5. **Provide all necessary data:**
   ```cpp
   // If template uses {foo}, data must include "foo"
   template: "{foo} and {bar}"
   data: {"foo": "value1", "bar": "value2"}
   ```

### DON'T ❌

1. **Don't include logic in templates:**
   ```
   ❌ "{if count > 1 then 's' else ''}"
   ✅ Use separate placeholder: "{plural}"
   ```

2. **Don't nest templates:**
   ```
   ❌ "Result: {template:{nested}}"
   ✅ Flatten: "Result: {nested}"
   ```

3. **Don't use HTML/markup in templates (for CLI):**
   ```
   ❌ "<b>{name}</b>"
   ✅ "**{name}**" or just "{name}"
   ```

4. **Don't expose sensitive data in templates:**
   ```
   ❌ "Password: {password}"
   ✅ "Password: ********"
   ```

## Future Enhancements

Potential future features (not in v2.1):

- **Conditional placeholders:** `{count} message{count>1:s}`
- **Formatting specifiers:** `{price:$.2f}` for currency
- **Nested objects:** `{user.name}` for nested data
- **Localization keys:** `template_id: "user.greeting"` + locale files
- **Rich formatting:** Color codes, bold, italic for terminal output

## Related Documents

- `docs/COMMAND_OUTPUT_FORMAT_SPEC.md` - v2.0 plain text specification
- `docs/PLUGIN_CONTEXT_ENHANCEMENT.md` - Plugin development guide
- `client/python-client/interactive_client.py` - Client implementation

## Version History

- **v2.1** (2025-10-22): Introduced template-based responses
- **v2.0** (2025-10-22): Plain text output specification
- **v1.0** (Earlier): Raw JSON responses

## Status

✅ **Specification Approved**  
🔄 **Implementation:** In Progress  
📅 **Target Completion:** Today (October 22, 2025)

## Compliance Checklist

For each plugin command:

- [ ] Returns `status: "ok"` or `status: "error"`
- [ ] Includes `template` field for formatted output
- [ ] Includes `data` object with all template placeholders
- [ ] All data values are JSON-safe (properly escaped)
- [ ] Template includes appropriate emojis/formatting
- [ ] Handles singular/plural forms correctly
- [ ] Tested with client-side rendering
- [ ] Documentation updated with examples

## Summary

**Key Points:**

1. All plugins return `template` + `data` structure
2. Client renders templates by replacing `{placeholders}`
3. Backward compatible with `message` and `result` fields
4. Enables consistent formatting across all plugins
5. Future-proof for localization and customization

**Example Response:**
```json
{
  "status": "ok",
  "template": "👤 You are: {display_name} (ID: {client_id})",
  "data": {
    "display_name": "Alice",
    "client_id": "client-abc123"
  }
}
```

**Rendered Output:**
```
✅ 👤 You are: Alice (ID: client-abc123)
```

# Manifest Schema Fix

## Issue
Plugin upload was failing with validation errors:
- Missing `manifest_version` field
- Missing `plugin_version` field (was using `version`)
- Missing `input_schema` for each command
- Missing `output_schema` for each command

## Root Cause
The example plugin manifests were using an outdated format that didn't match the official schema defined in:
`specs/001-websocket-plugin-server/contracts/manifest_schema.json`

## Required Schema Fields

### Top Level (Required)
- `manifest_version` (string) - Version of manifest format (e.g., "1.0")
- `plugin_name` (string) - Human-readable plugin name
- `plugin_version` (string) - Plugin version (e.g., "1.0.0")
- `commands` (array) - List of plugin commands

### Optional Top Level
- `plugin_id` (string) - Unique identifier
- `description` (string) - Plugin description
- `author` (string) - Plugin author

### Command Fields (Required)
- `name` (string) - Command name (e.g., "echo")
- `description` (string) - Command description
- `input_schema` (object) - JSON Schema for input validation
- `output_schema` (object) - JSON Schema for output format

### Optional Command Fields
- `required_permission` (string | null) - Permission required to execute

## Files Fixed

### 1. Echo Plugin Manifest
**File**: `server/plugins/examples/echo-plugin/manifest.json`

**Changes**:
- ✅ Added `manifest_version: "1.0"`
- ✅ Renamed `version` → `plugin_version`
- ✅ Renamed `parameters` → `input_schema` for each command
- ✅ Added `output_schema` for each command

**Commands Updated**:
- `echo` - Input: {message: string}, Output: {status, message}
- `uppercase` - Input: {message: string}, Output: {status, result}
- `reverse` - Input: {message: string}, Output: {status, result}

### 2. Add Plugin Manifest
**File**: `server/plugins/examples/add-plugin/manifest.json`

**Changes**:
- ✅ Added `manifest_version: "1.0"`
- ✅ Renamed `version` → `plugin_version`
- ✅ Renamed `parameters` → `input_schema` for each command
- ✅ Added `output_schema` for each command

**Commands Updated**:
- `add` - Input: {a: number, b: number}, Output: {status, result}
- `multiply` - Input: {a: number, b: number}, Output: {status, result}

### 3. Example Manifest Template
**File**: `server/web/manifest.example.json`

**Changes**:
- ✅ Added `manifest_version: "1.0"`
- ✅ Reordered fields to match schema
- ✅ Added `input_schema` and `output_schema` for both commands
- ✅ Removed non-standard `usage` field
- ✅ Removed `min_server_version` (not in schema)

## Correct Manifest Format

```json
{
  "manifest_version": "1.0",
  "plugin_id": "my-plugin",
  "plugin_name": "My Plugin",
  "plugin_version": "1.0.0",
  "description": "Optional description",
  "author": "Optional author",
  "commands": [
    {
      "name": "command_name",
      "description": "What this command does",
      "input_schema": {
        "type": "object",
        "properties": {
          "param1": {
            "type": "string",
            "description": "First parameter"
          }
        },
        "required": ["param1"]
      },
      "output_schema": {
        "type": "object",
        "properties": {
          "status": {
            "type": "string"
          },
          "result": {
            "type": "string"
          }
        }
      },
      "required_permission": null
    }
  ]
}
```

## Validation
The validator uses AJV (Another JSON Schema Validator) with the schema from:
`specs/001-websocket-plugin-server/contracts/manifest_schema.json`

All manifests now pass validation with:
- ✅ All required top-level fields present
- ✅ All required command fields present
- ✅ Proper JSON Schema format for input/output schemas
- ✅ Consistent field naming across all examples

## Testing
After these changes, plugin upload should succeed. You can verify by:

1. Upload echo-plugin via the UI
2. Upload add-plugin via the UI
3. Both should show "Upload successful" instead of validation errors

## Next Steps
1. Try uploading the plugins again
2. If successful, enable them and test the commands
3. Use these manifests as templates for future plugins

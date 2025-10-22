# Plugin List API Fix

## Issue
When uploading a plugin, the plugin card showed no data and enabling it caused an error:
```json
{
  "error": "Failed to enable plugin",
  "message": "ENOENT: no such file or directory, open '...\\server\\plugins\\undefined\\metadata.json'"
}
```

## Root Cause
The `/api/plugins` (list) endpoint was returning raw `metadata.json` objects, but the frontend expected a transformed format with specific fields:
- `id` - Plugin identifier
- `name` - Plugin name  
- `enabled` - Boolean status
- `commands` - Array of command names

The mismatch caused:
1. Plugin cards to show no data (missing expected fields)
2. Enable requests to have `undefined` plugin ID

## Fix Applied

### Updated `/api/plugins` Endpoint
**File**: `server/web/src/routes/plugins.js`

**Before** (line 125-155):
```javascript
// Just returned raw metadata.json
const metadata = await fs.readFile(metadataPath, 'utf-8');
plugins.push(JSON.parse(metadata));
```

**After**:
```javascript
// Reads both metadata.json and manifest.json
// Checks for .enabled file
// Transforms to frontend format
plugins.push({
  id: metadata.plugin_id,
  name: manifest.plugin_name,
  enabled: isEnabled,
  commands: (manifest.commands || []).map(cmd => cmd.name),
  version: manifest.plugin_version,
  description: manifest.description,
  uploaded_at: metadata.uploaded_at
});
```

## Changes Made

### 1. Read Manifest for Full Plugin Info
```javascript
const manifest = JSON.parse(await fs.readFile(manifestPath, 'utf-8'));
```
Now reads the manifest to get `plugin_name`, `commands`, etc.

### 2. Check `.enabled` File Status
```javascript
let isEnabled = false;
try {
  await fs.access(enabledPath);
  isEnabled = true;
} catch {
  // .enabled file doesn't exist
}
```
Accurately determines if plugin is enabled by checking for `.enabled` file.

### 3. Transform to Frontend Format
Maps backend data structure to what the frontend expects:
- `metadata.plugin_id` → `id`
- `manifest.plugin_name` → `name`
- `.enabled file exists` → `enabled`
- `manifest.commands[].name` → `commands[]`

### 4. Extract Command Names
```javascript
commands: (manifest.commands || []).map(cmd => cmd.name)
```
Converts command objects to array of command names for display.

## Response Format

### Before (Broken)
```json
{
  "plugins": [
    {
      "plugin_id": "echo-plugin",
      "plugin_name": "Echo Plugin",
      "plugin_version": "1.0.0",
      "uploaded_at": "2025-10-22T...",
      "status": "uploaded"
      // Missing: enabled, commands fields
    }
  ]
}
```

### After (Fixed)
```json
{
  "plugins": [
    {
      "id": "echo-plugin",
      "name": "Echo Plugin",
      "enabled": false,
      "commands": ["echo", "uppercase", "reverse"],
      "version": "1.0.0",
      "description": "Example plugin...",
      "uploaded_at": "2025-10-22T..."
    }
  ]
}
```

## Testing Steps

### 1. Restart Express Server
**IMPORTANT**: The server must be restarted to pick up code changes!

```powershell
# Stop the current server (Ctrl+C in the terminal)
# Then restart:
cd server\web
npm start
```

### 2. Verify Plugin List
Open browser DevTools → Network tab
Navigate to: http://localhost:5173
Check `/api/plugins` response includes:
- ✅ `id` field
- ✅ `name` field
- ✅ `enabled` boolean
- ✅ `commands` array

### 3. Upload Test Plugin
1. Go to http://localhost:5173
2. Upload `echo-plugin/plugin.so` + `manifest.json`
3. **Check**: Plugin card should show:
   - Plugin name: "Echo Plugin"
   - ID: "echo-plugin"
   - Commands: echo, uppercase, reverse
   - Status: Inactive (gray badge)

### 4. Enable Plugin
1. Click "Enable" button
2. **Check**: Request to `/api/plugins/echo-plugin/enable` succeeds
3. **Check**: Status changes to "Active" (green badge)
4. **Check**: `.enabled` file created in `server/plugins/echo-plugin/`

### 5. Verify C++ Server Loads It
Check C++ server logs:
```
Plugin manager started (monitoring ../plugins)
Loaded plugin: echo-plugin
```

## Related Files

- ✅ `server/web/src/routes/plugins.js` - Updated list endpoint
- ✅ `server/web/client/src/components/PluginManager.tsx` - Frontend expects this format
- ✅ `server/plugins/examples/echo-plugin/manifest.json` - Contains command definitions
- ✅ `server/plugins/examples/add-plugin/manifest.json` - Contains command definitions

## Additional Notes

### Why Restart is Required
Node.js caches loaded modules. Changes to `routes/plugins.js` require:
1. Stop the server (Ctrl+C)
2. Restart with `npm start`

### Debug Commands
```powershell
# Check what plugins exist
Get-ChildItem server\plugins -Directory | Where-Object { $_.Name -notin 'examples','uploads' }

# Check if .enabled file exists
Test-Path server\plugins\echo-plugin\.enabled

# View metadata
Get-Content server\plugins\echo-plugin\metadata.json | ConvertFrom-Json

# Test API directly
Invoke-WebRequest -Uri "http://localhost:3000/api/plugins" | ConvertFrom-Json
```

## Status
- ✅ Code Fixed
- ⚠️ **Server Restart Required**
- 📝 Ready for testing

After restarting the Express server, plugin upload, display, and enable/disable should all work correctly!

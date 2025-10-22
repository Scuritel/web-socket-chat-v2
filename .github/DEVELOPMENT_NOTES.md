# Development Notes & Known Issues

## Critical Workflow Notes

### Terminal Session Management

**Issue**: When running the server in a background terminal session, executing additional terminal commands in the same session will cause the server process to terminate.

**Root Cause**: Background processes in PowerShell/Bash terminals share the session context. Running new commands can interfere with or terminate background processes.

**Solution**: Always use separate terminal sessions during development:

```
┌─────────────────────────────────────┐
│ Terminal 1: Server Session          │
│ - Start server here                 │
│ - Keep dedicated to server process  │
│ - Don't run other commands          │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│ Terminal 2: Development Session     │
│ - Build commands (make, cmake)      │
│ - File operations (cp, mv, mkdir)   │
│ - Testing commands                  │
│ - Client operations                 │
└─────────────────────────────────────┘
```

**Best Practices**:
1. Open Terminal 1 → Start server → Leave it running
2. Open Terminal 2 → Do all your development work
3. If server stops unexpectedly, check if you ran commands in Terminal 1
4. When testing plugins, wait 2 seconds for auto-reload instead of restarting

**Example Workflow**:
```powershell
# Terminal 1 (Server)
cd server/socket/build
$env:PATH += ';C:\cygwin64\bin'
.\socket-server.exe --port 9000
# Leave this running - don't type anything else here!

# Terminal 2 (Development)
cd server/plugins/examples/uppercase-plugin/build
cmake .. && make
cp plugin.so ../../uppercase-plugin/
# Server auto-reloads within 2 seconds
```

---

## Plugin Development

### Plugin Auto-Reload
- Server monitors `plugins/` directory every 2 seconds
- Detects new plugins, modified manifests, and deleted plugins
- No manual restart needed for plugin changes
- Wait 2-3 seconds after deployment to see plugin load

### Plugin Requirements
- Must have valid `manifest.json` with required fields:
  - `manifest_version`
  - `plugin_id`
  - `plugin_name`
  - `plugin_version`
  - `commands` array (can be empty for transform-only plugins)
- Must have `.enabled` file in plugin directory
- Binary name: `plugin.so` (Linux/Cygwin) or `plugin.dll` (Windows)

### Transformation Plugins
- Can have zero commands if they only provide `transform_message` hook
- Must set `has_transform: true` in manifest
- Server validates plugin provides at least one functionality (commands OR hooks)

---

## Build System

### Clean Rebuilds
When modifying core server files, always do a clean rebuild:
```bash
cd server/socket/build
make clean && make
```

### Plugin Builds
Plugins have separate build systems:
```bash
cd server/plugins/examples/<plugin-name>/build
cmake ..
make
```

---

## Common Issues

### Issue: Plugin Not Loading
**Symptoms**: Plugin directory exists, but server doesn't load it

**Checklist**:
1. ✅ Check `.enabled` file exists in plugin directory
2. ✅ Verify `manifest.json` has all required fields (`plugin_id`, `plugin_name`, etc.)
3. ✅ Ensure plugin provides commands OR hooks (not empty)
4. ✅ Check binary name is `plugin.so` or `plugin.dll`
5. ✅ Wait 2-3 seconds for auto-reload
6. ✅ Check server logs for error messages

### Issue: Server Stops Unexpectedly
**Likely Cause**: Ran commands in server's terminal session

**Solution**: Restart server in Terminal 1, continue work in Terminal 2

### Issue: Changes Not Taking Effect
**Likely Cause**: Using old binary, forgot to rebuild

**Solution**: 
```bash
make clean && make  # For server
cmake .. && make    # For plugins
```

---

## Testing Checklist

### Server Testing
- [ ] Server starts without errors
- [ ] All plugins load successfully
- [ ] Client can connect
- [ ] Commands work as expected
- [ ] Error messages are clear

### Plugin Testing
- [ ] Plugin loads (check server output)
- [ ] Commands registered (visible in server log)
- [ ] Transform hooks detected (see "✓ Loaded transform_message hook")
- [ ] Functionality works (test with client)
- [ ] Errors handled gracefully

---

## Debugging Tips

### Enable Verbose Logging
```bash
./socket-server --port 9000 --debug  # If debug flag exists
```

### Check Plugin Loading
Look for these lines in server output:
```
Loading plugin: <plugin-id> from ../../plugins/<plugin-id>/plugin.so
✓ Loaded transform_message hook        # For transformation plugins
Loaded command: <cmd-name>             # For each command
Plugin loaded: <plugin-id> (N commands)
```

### Monitor Auto-Reload
Watch for:
```
Plugin change detected
Unloading plugin: <plugin-id>
Loading plugin: <plugin-id>
```

---

## Future Improvements

### Potential Enhancements
1. Add explicit server restart command
2. Improve terminal session isolation
3. Add `--watch` mode with explicit file monitoring logs
4. Plugin health checks with status endpoint
5. Better error messages for malformed manifests

### Known Limitations
- Background terminal processes can be fragile
- Auto-reload interval is fixed at 2 seconds
- No plugin dependency management yet
- No plugin unload hooks (coming soon)

---

**Last Updated**: October 22, 2025
**Maintainer**: Development Team

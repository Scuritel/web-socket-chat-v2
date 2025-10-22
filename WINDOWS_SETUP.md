# Windows Setup Instructions

## Running the C++ WebSocket Server on Windows

The C++ server is built with Cygwin, so it requires Cygwin DLLs to run.

### Prerequisites
- Cygwin installed at `C:\cygwin64\` (or adjust path accordingly)

### Quick Start (PowerShell)

**1. Add Cygwin to PATH:**
```powershell
$env:Path += ";C:\cygwin64\bin"
```

**2. Navigate to build directory:**
```powershell
cd server\socket\build
```

**3. Start the server:**
```powershell
.\socket-server.exe --port 9000
```

### Expected Output

When the server starts successfully, you should see:
```
WebSocket server starting on port 9000
Plugin manager started (monitoring ../plugins)
```

If a plugin is enabled (has `.enabled` file), you should see within 2 seconds:
```
Loading plugin: echo-plugin from ../plugins/echo-plugin/plugin.so
✓ Plugin loaded: echo-plugin
```

### Troubleshooting

#### Server exits immediately
- **Cause:** Missing Cygwin DLLs
- **Fix:** Make sure you ran `$env:Path += ";C:\cygwin64\bin"`

#### "cyg*.dll not found" error
- **Cause:** Cygwin not installed or different installation path
- **Fix:** Install Cygwin or adjust the PATH to your Cygwin bin directory

#### Port already in use
- **Cause:** Previous server instance still running
- **Fix:** 
  ```powershell
  # Find process using port 9000
  netstat -ano | findstr :9000
  
  # Kill the process (replace <PID> with the actual PID)
  taskkill /F /PID <PID>
  ```

### Alternative: Using Cygwin Terminal

Instead of PowerShell, you can use Cygwin's bash terminal:

**1. Open Cygwin terminal**

**2. Navigate to build directory:**
```bash
cd /cygdrive/c/Users/Scuritel/Documents/Work/web-socket-chat-v2/server/socket/build
```

**3. Start the server:**
```bash
./socket-server.exe --port 9000
```

### Permanent PATH Setup (Optional)

To avoid adding Cygwin to PATH every time, add it to your system environment variables:

1. Open System Properties → Environment Variables
2. Edit the `Path` variable for your user or system
3. Add: `C:\cygwin64\bin`
4. Restart PowerShell

### Development Workflow

**Complete startup sequence:**

**Terminal 1 - C++ WebSocket Server:**
```powershell
$env:Path += ";C:\cygwin64\bin"
cd server\socket\build
.\socket-server.exe --port 9000
```

**Terminal 2 - Express Web Server:**
```powershell
cd server\web
npm start
```

**Terminal 3 - Python Interactive Client (optional):**
```powershell
cd client\python-client
python interactive_client.py
```

### Build Notes

- The server is built using Cygwin's GCC 13.4.0
- It produces a Windows executable (`.exe`) but depends on Cygwin runtime DLLs
- Plugin files (`.so`) are also Cygwin-compatible shared libraries

### Recent Fixes

#### Plugin Detection Fix (2025-10-22)
The C++ server now supports the `plugin.so` / `plugin.dll` naming convention used by the web upload interface. Previously it only looked for `lib<plugin-id>.so` naming.

**What changed:**
- Updated `plugin_manager.cpp` to check for `plugin.so` in addition to `lib*.so` and `cyg*.dll`
- Server was rebuilt with this fix
- Requires server restart to take effect

**To apply:**
1. Stop the running server (Ctrl+C)
2. Start it again following the steps above
3. Plugin should load within 2 seconds if enabled

See `server/socket/PLUGIN_FILENAME_FIX.md` for detailed information.

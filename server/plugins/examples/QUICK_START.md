# Quick Start: Example Plugins

## 🎯 You're Here! The Plugins Are Built ✅

Both example plugins have been successfully compiled:
- ✅ `add-plugin/plugin.so` (72 KB)
- ✅ `echo-plugin/plugin.so` (89 KB)

## 🚀 How to Use These Plugins

### Step 1: Start Your Servers (if not running)

**Terminal 1 - WebSocket Server:**
```bash
cd server/socket/build
./socket-server --port 9000
```

**Terminal 2 - Express Backend:**
```bash
cd server/web
npm start
# Should be running on port 3000
```

**Terminal 3 - Vite Dev UI:**
```bash
cd server/web
npm run dev
# Should be running on port 5173
```

### Step 2: Upload a Plugin

1. **Open the UI**: http://localhost:5173
   
2. **Upload Echo Plugin**:
   - Click "Select Plugin File" → Choose `server/plugins/examples/echo-plugin/plugin.so`
   - Click "Select Manifest File" → Choose `server/plugins/examples/echo-plugin/manifest.json`
   - Click "Upload Plugin"
   - Wait for success message

3. **Upload Add Plugin** (repeat):
   - Select `server/plugins/examples/add-plugin/plugin.so`
   - Select `server/plugins/examples/add-plugin/manifest.json`
   - Click "Upload Plugin"

### Step 3: Enable the Plugins

- In the plugin list, click "Enable" for each plugin
- Wait 2 seconds for the C++ server to detect and load them
- Check the C++ server logs for: "Loaded plugin: echo-plugin" and "Loaded plugin: add-plugin"

### Step 4: Test the Plugins

**Using the Interactive Client:**

```bash
cd client/python-client
python interactive_client.py
```

**Test Echo Plugin:**
```
[client-abc]> /register TestUser
✅ Registered as: TestUser

[client-abc]> /plugin echo-plugin echo {"message":"Hello World"}
✅ Plugin response:
{
  "status": "success",
  "message": "Hello World"
}

[client-abc]> /plugin echo-plugin uppercase {"message":"make this loud"}
✅ Plugin response:
{
  "status": "success",
  "result": "MAKE THIS LOUD"
}

[client-abc]> /plugin echo-plugin reverse {"message":"WebSocket"}
✅ Plugin response:
{
  "status": "success",
  "result": "tekcoSbeW"
}
```

**Test Add Plugin:**
```
[client-abc]> /plugin add-plugin add {"a":10,"b":5}
✅ Plugin response:
{
  "status": "success",
  "result": 15
}

[client-abc]> /plugin add-plugin multiply {"a":7,"b":6}
✅ Plugin response:
{
  "status": "success",
  "result": 42
}
```

## 🔧 Rebuilding Plugins

If you make changes to the plugin code:

**Windows (PowerShell with Cygwin):**
```powershell
$env:Path += ";C:\cygwin64\bin"
cd server\plugins\examples
.\build-plugins.ps1
```

**Linux/macOS:**
```bash
cd server/plugins/examples
chmod +x build-plugins.sh
./build-plugins.sh
```

**Build specific plugin:**
```powershell
.\build-plugins.ps1 -Plugin echo-plugin
```

After rebuilding:
1. Disable the plugin in the UI
2. Delete it
3. Re-upload the new `plugin.so` and `manifest.json`
4. Enable it again

## 📋 What Each Plugin Does

### Echo Plugin (Text Manipulation)
- **echo** - Returns your message unchanged (great for testing)
- **uppercase** - Converts text to UPPERCASE
- **reverse** - Reverses character order

### Add Plugin (Arithmetic)
- **add** - Adds two numbers
- **multiply** - Multiplies two numbers

## 🎓 Next Steps

1. **Explore the Code**: Look at `echo.cpp` and `add.cpp` to see how they work
2. **Modify a Plugin**: Try changing the uppercase command to lowercase
3. **Create Your Own**: Use these as templates for custom plugins
4. **Read the Docs**: Check `README.md` in each plugin directory

## 🐛 Troubleshooting

**Plugin not loading?**
- Check C++ server logs: Look for "Loaded plugin: <name>"
- Verify `.enabled` file exists: `ls server/plugins/echo-plugin/`
- Wait 2 seconds after enabling (polling interval)

**Build errors?**
- Ensure cmake is in PATH: `$env:Path += ";C:\cygwin64\bin"`
- Check CMake version: `cmake --version` (need 3.15+)
- Verify C++ compiler: `g++ --version` (need C++17 support)

**Upload failed?**
- Check file sizes (must be < 50MB)
- Verify both files selected (plugin + manifest)
- Check Express server logs for errors

## 📝 File Locations

After successful upload, files are stored at:
```
server/plugins/
├── echo-plugin/
│   ├── plugin.so         # Compiled plugin
│   ├── manifest.json     # Plugin metadata
│   └── .enabled          # Enable flag (if enabled)
├── add-plugin/
│   ├── plugin.so
│   ├── manifest.json
│   └── .enabled
└── examples/
    ├── echo-plugin/      # Source code
    └── add-plugin/       # Source code
```

---

**Congratulations! 🎉** You now have two working plugins demonstrating text manipulation and arithmetic operations. Use them as templates for building your own!

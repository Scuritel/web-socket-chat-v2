# WebSocket Chat - Plugin Manager

A modern web interface for managing server plugins (.so/.dll) for the WebSocket chat server.

## Features

### 🔌 Plugin Management
- Upload .so/.dll plugin files to the server
- Enable/disable plugins dynamically
- View plugin commands and state
- Delete plugins
- Real-time status updates

## Architecture

- **Backend**: Express.js API server (port 3000)
- **Frontend**: Vite + React + TypeScript (port 5173 in dev)
- **Build Tool**: Vite for fast HMR and optimized production builds

## Getting Started

### Development Mode

Run both the backend API server and Vite dev server:

```bash
# Terminal 1: Start Express backend
npm start

# Terminal 2: Start Vite dev server
npm run dev
```

Then open http://localhost:5173 in your browser.

The Vite dev server proxies `/api` requests to the Express backend.

### Production Build

Build the frontend and run everything from one server:

```bash
# Build the frontend
npm run build

# Start the server (serves both API and static frontend)
NODE_ENV=production npm start
```

Then open http://localhost:3000

## Project Structure

```
server/web/
├── client/                 # Vite frontend application
│   ├── index.html         # Entry HTML
│   └── src/
│       ├── main.tsx       # React entry point
│       ├── App.tsx        # Main app component
│       └── components/
│           └── PluginManager.tsx    # Plugin management UI
├── src/                   # Express backend
│   ├── index.js           # Main server file
│   └── routes/            # API routes
├── dist/                  # Built frontend (after npm run build)
├── vite.config.ts         # Vite configuration
├── tsconfig.json          # TypeScript configuration
└── package.json           # Dependencies and scripts
```

## Using the Plugin Manager

### Uploading Plugins

Plugins require **two files**:

1. **Plugin library** (.so on Linux, .dll on Windows)
2. **Manifest file** (manifest.json) - describes the plugin

**Steps:**
1. Select your compiled plugin file (.so/.dll)
2. Select the corresponding manifest.json
3. Click "Upload Plugin"
4. View the plugin in the installed plugins list

### Creating a Manifest File

Create a `manifest.json` file alongside your plugin:

```json
{
  "plugin_name": "My Plugin",
  "plugin_version": "1.0.0",
  "plugin_id": "my-plugin",
  "description": "Description of what the plugin does",
  "author": "Your Name",
  "commands": [
    {
      "name": "mycommand",
      "description": "What this command does",
      "usage": "/plugin my-plugin mycommand <args>"
    }
  ],
  "min_server_version": "1.0.0"
}
```

See `manifest.example.json` for a complete example.

### Managing Plugins

- **Enable/Disable**: Toggle plugin activation
- **View Commands**: See what commands the plugin provides
- **Delete**: Remove plugin from server
- **Status**: Active (enabled) or Inactive (disabled)

### Creating Plugins

Plugins must follow the server's plugin interface. Example:

```c
// my_plugin.c
#include <string.h>
#include <stdlib.h>

const char* plugin_id() {
    return "my_plugin";
}

const char** get_commands(size_t* count) {
    static const char* commands[] = {"greet", "status"};
    *count = 2;
    return commands;
}

char* execute_command(const char* command, const char* params) {
    if (strcmp(command, "greet") == 0) {
        return strdup("Hello from plugin!");
    }
    return NULL;
}

void plugin_init() {}
void plugin_cleanup() {}
```

Compile:
```bash
# Linux
gcc -shared -fPIC my_plugin.c -o my_plugin.so

# Windows (MinGW)
gcc -shared my_plugin.c -o my_plugin.dll
```

## API Endpoints

### Plugin Management
- `GET /api/plugins` - List all plugins
- `POST /api/plugins/upload` - Upload a new plugin
- `POST /api/plugins/:id/enable` - Enable a plugin
- `POST /api/plugins/:id/disable` - Disable a plugin
- `DELETE /api/plugins/:id` - Delete a plugin

### Admin
- `POST /api/admin/kill-switch` - Trigger kill switch
- `GET /api/admin/status` - Get server status

### Commands
- `GET /api/commands` - List all available commands

## Technologies

- **Frontend**: React 18, TypeScript, Vite
- **Backend**: Express.js, Node.js
- **Build**: Vite for fast development and optimized production builds
- **Plugins**: Native .so/.dll loaded via dlopen/LoadLibrary on server

## Security Notes

- File uploads are rate-limited to prevent abuse
- Plugin validation is performed server-side
- Plugins run with server privileges - only upload trusted code
- Always validate and sanitize plugin inputs

## Troubleshooting

**Port conflicts**: If port 3000 or 5173 is in use, update `.env` or `vite.config.ts`

**Module not found**: Run `npm install` to ensure all dependencies are installed

**Plugin won't load**: Ensure plugin exports required functions (plugin_id, get_commands, execute_command)

**Build errors**: Clear the `dist/` folder and rebuild with `npm run build`

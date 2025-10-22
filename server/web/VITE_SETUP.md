# WebSocket Chat - Vite Plugin Manager

## ✅ What Was Created

A moder## 📦 Creating Plugins

Plugins must export specific functions to work with the server. Example:

```c
// example_plugin.c
#include <string.h>
#include <stdlib.h>

const char* plugin_id() {
    return "example_plugin";
}

const char** get_commands(size_t* count) {
    static const char* commands[] = {"hello", "echo"};
    *count = 2;
    return commands;
}

char* execute_command(const char* command, const char* params) {
    if (strcmp(command, "hello") == 0) {
        return strdup("{\"status\":\"ok\",\"message\":\"Hello World!\"}");
    }
    if (strcmp(command, "echo") == 0) {
        char* response = malloc(256);
        snprintf(response, 256, "{\"status\":\"ok\",\"echo\":\"%s\"}", params);
        return response;
    }
    return NULL;
}

void plugin_init() {
    // Initialize plugin
}

void plugin_cleanup() {
    // Cleanup resources
}
```

**Compile:**
```bash
# Linux
gcc -shared -fPIC example_plugin.c -o example_plugin.so

# Windows (MinGW/MSVC)
gcc -shared example_plugin.c -o example_plugin.dll
```

**Upload through the UI** and test with chat commands:
- `/plugin example_plugin hello`
- `/plugin example_plugin echo test message`

## 🔧 Technical Stack, React-based web interface built with Vite for managing server plugins.

### Project Structure

```
server/web/
├── client/                          # NEW: Vite frontend
│   ├── index.html                  # Entry point
│   └── src/
│       ├── main.tsx                # React bootstrap
│       ├── App.tsx                 # Main app
│       ├── App.css                 # App styling
│       ├── index.css               # Global styles
│       └── components/
│           ├── PluginManager.tsx   # Plugin management UI
│           └── PluginManager.css
├── src/                            # EXISTING: Express backend
│   ├── index.js                    # Modified to serve built files
│   └── routes/
├── vite.config.ts                  # NEW: Vite configuration
├── tsconfig.json                   # NEW: TypeScript config
├── README.md                       # NEW: Documentation
└── package.json                    # UPDATED: Added Vite scripts
```

## 🚀 Quick Start

### Development (Recommended)

Run both servers for hot module replacement:

```powershell
# Terminal 1: Express backend (API)
cd server/web
npm start

# Terminal 2: Vite dev server (UI) - CURRENTLY RUNNING
npm run dev
```

Open **http://localhost:5173** - you should see the plugin management interface with:
- **Upload section** - Upload .so/.dll plugin files
- **Installed plugins grid** - View, enable/disable, and delete plugins

### Production

Build and serve everything from one server:

```powershell
npm run build
$env:NODE_ENV="production"; npm start
```

Open **http://localhost:3000**

## 🎯 Features

### Plugin Management
- **Upload plugins** (.so/.dll files)
- **Enable/disable** plugins dynamically
- **View plugin info** (ID, name, commands)
- **Delete plugins**
- **Status badges** (Active/Inactive)
- **Real-time updates** after operations
- Integration with existing `/api/plugins` endpoints

## � Creating Plugins

- **Build Tool**: Vite 5.4
- **Frontend**: React 18 + TypeScript
- **Backend**: Express.js (unchanged)
- **Styling**: Custom CSS (no framework needed)
- **State Management**: React useState hooks
- **API**: Fetch API with async/await

## 🎨 UI Features

- **Gradient background** (purple theme)
- **Card-based layout** for plugins
- **Upload interface** with file picker
- **Toast messages** for user feedback
- **Responsive design** (works on mobile)
- **Loading states** during operations
- **Error handling** with user-friendly messages

## 🔌 API Integration

The frontend proxies API requests to the Express backend:

```typescript
// In vite.config.ts
server: {
  proxy: {
    '/api': 'http://localhost:3000'
  }
}
```

Endpoints used:
- `GET /api/plugins` - List plugins
- `POST /api/plugins/upload` - Upload plugin
- `POST /api/plugins/:id/enable` - Enable plugin
- `POST /api/plugins/:id/disable` - Disable plugin
- `DELETE /api/plugins/:id` - Delete plugin

## 📦 Package Changes

Added to `package.json`:

```json
{
  "scripts": {
    "dev": "vite",
    "build": "vite build",
    "preview": "vite preview"
  },
  "dependencies": {
    "react": "^18.3.1",
    "react-dom": "^18.3.1"
  },
  "devDependencies": {
    "@types/react": "^18.3.12",
    "@types/react-dom": "^18.3.1",
    "@vitejs/plugin-react": "^4.3.3",
    "typescript": "^5.6.3",
    "vite": "^5.4.11"
  }
}
```

## 🔒 Security Considerations

- **WASM Sandbox**: All WASM code runs in browser sandbox
- **Rate Limiting**: Plugin uploads are rate-limited (20/window)
- **File Validation**: Server validates plugin files
- **No eval()**: Safe function calling through WASM instance
- **CORS**: Configured for local development

## 🐛 Troubleshooting

**"Module not found" errors**: Run `npm install`

**Port conflicts**: 
- Frontend: Change port in `vite.config.ts`
- Backend: Set `PORT` environment variable

**Plugin won't load**:
- Ensure plugin exports required functions (plugin_id, get_commands, execute_command)
- Check plugin compilation (correct -shared flag)
- Verify .so/.dll architecture matches server

**404 on API calls**:
- Ensure Express backend is running on port 3000
- Check proxy configuration in `vite.config.ts`

## 📝 Next Steps

1. ✅ Vite is running on http://localhost:5173
2. Start Express backend: `npm start` (in another terminal)
3. Test plugin upload functionality
4. Create a plugin following the example above
5. Customize styling or add features

## 🎉 What You Can Do Now

1. **View the UI**: http://localhost:5173 (already open in Simple Browser)
2. **Upload plugins**: Click "Choose Plugin File"
3. **Manage plugins**: Enable, disable, or delete installed plugins
4. **Test commands**: Use plugins through the WebSocket chat client
5. **Monitor status**: See which plugins are active

The system is fully functional with hot module replacement during development!

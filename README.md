# WebSocket Plugin Server

A high-performance, real-time messaging system with dynamic plugin loading capabilities. Built with C++ (WebSocket server) and Node.js (management API), this system allows you to extend functionality without server restarts.

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)]()
[![License](https://img.shields.io/badge/license-MIT-blue)]()

## 🚀 Quick Start

Get the server running in **5 minutes**, then connect with the interactive client:

### Prerequisites

- **C++ Compiler:** g++ 7+ or clang++ 5+ with C++17 support
- **CMake:** 3.15 or higher
- **Node.js:** 18+ with npm
- **Operating System:** Linux, macOS, or Windows with Cygwin

### 1. Clone the Repository

```bash
git clone <repository-url>
cd web-socket-chat-v2
```

### 2. Build the C++ WebSocket Server

```bash
cd server/socket
mkdir build && cd build
cmake ..
make

# Verify build
./socket-server --help
```

Expected output: Server starts without errors.

### 3. Install Web Server Dependencies

```bash
cd ../../web
npm install

# Run tests to verify
npm test
```

Expected output: `6 passing`

### 4. Configure Environment

Create `server/web/.env`:

```env
# Server configuration
PORT=3000
NODE_ENV=development

# Authentication (CHANGE THESE!)
ADMIN_USERNAME=admin
ADMIN_PASSWORD=your_secure_password_here

# File upload limits
MAX_PLUGIN_SIZE_MB=50
```

### 5. Start the Servers

**Terminal 1 - WebSocket Server:**
```bash
cd server/socket/build
./socket-server --port 9000
```

**Terminal 2 - Management API:**
```bash
cd server/web
npm start
```

### 6. Access the Management UI

Open your browser to: **http://localhost:3000/pages/plugins/**

- **Username:** `admin`
- **Password:** (the password you set in `.env`)

You should see the plugin management interface!

### 7. Connect with Interactive Client

**Terminal 3 - Interactive Client:**
```bash
cd client/python-client
pip install -r requirements.txt
python interactive_client.py

# Or connect to remote server
python interactive_client.py --host example.com --port 9000
```

You'll see a REPL interface. Type `/help` to see available commands!

---

## 💬 Interactive Client Demo

The interactive client provides a chat-like interface for testing:

```
$ python interactive_client.py
============================================================
🚀 WebSocket Plugin Server - Interactive Client
============================================================
Connecting to ws://localhost:9000...
✅ Connected to ws://localhost:9000

[client-abc123]> /help

📋 Available server commands:
  • register
  • broadcast
  • direct_message
  • plugin_command
  • help

� Available plugin commands:
  • /echo                 - Echo back a message [echo-plugin]
  • /greet                - Returns a greeting [my-plugin]

�🔧 Client Commands:
  /help                              - Show this help
  /register [display_name]           - Register with server
  /broadcast <message>               - Send to all clients
  /dm <target_id> <message>          - Send private message
  /plugin <plugin_id> <cmd> [params] - Execute plugin
  /<plugin_cmd> [args...]            - Execute plugin directly
  /status                            - Show connection info
  /quit                              - Exit

[client-abc123]> /register Alice
✅ Registered as: Alice (ID: client-abc123)

[client-abc123]> /broadcast Hello World!
✅ Broadcast sent

[client-abc123]> /echo hello world
✅ Plugin response:
{
  "status": "ok",
  "result": "ECHO: hello world"
}

[client-abc123]> /greet "John Doe" 30
✅ Plugin response:
{
  "status": "ok",
  "result": "Hello John Doe, age 30!"
}
```

**Pro Tip:** Open multiple terminals with `interactive_client.py` to simulate multi-user chat!

---

## 📋 What You Can Do Now

### Use the Interactive Client (Recommended)

The interactive client provides a REPL interface for real-time communication:

```bash
cd client/python-client
python interactive_client.py
```

**Available Commands:**
- `/help` - Show all available commands (including plugin commands)
- `/register [name]` - Register with server (required first step)
- `/broadcast <message>` - Send message to all connected clients
- `/dm <client_id> <message>` - Send private message
- `/plugin <id> <cmd> [params]` - Execute plugin command (full syntax)
- `/<plugin_cmd> [args...]` - Execute plugin directly with positional arguments
- `/status` - Show connection status
- `/quit` - Exit client

**Example Session:**
```
[client-abc123]> /register Alice
✅ Registered as: Alice (ID: client-abc123)

[client-abc123]> /broadcast Hello everyone!
✅ Broadcast sent

[client-abc123]> /echo hello world
✅ Plugin response:
{
  "status": "ok",
  "result": "ECHO: hello world"
}

[client-abc123]> /greet "John Doe" 30
✅ Plugin response:
{
  "status": "ok",
  "result": "Hello John Doe, age 30!"
}

[client-abc123]> /quit
👋 Goodbye!
```

### Upload a Plugin

1. Navigate to the management UI
2. Click "Upload Plugin"
3. Select the example plugin:
   - Binary: `server/plugins/examples/echo-plugin/plugin.so` (or `add-plugin/plugin.so`)
   - Manifest: `server/plugins/examples/echo-plugin/manifest.json`
4. Click "Upload"

### Enable and Test a Plugin

1. Click "Enable" on the uploaded plugin
2. Wait 2 seconds for the plugin to load
3. Test with the interactive client:

```bash
# In a new terminal
cd client/python-client
python interactive_client.py

# In the client REPL
/register TestUser
/plugin echo-plugin echo {"message":"Hello Plugin!"}
```

### Using the CLI Client (Non-Interactive)

For scripting or one-off commands, use the original CLI:

```bash
cd client/python-client

# Register
python cli.py --command register --client-id test-client

# Invoke plugin
python cli.py --command plugin_command \
  --plugin-id echo-plugin \
  --plugin-command echo \
  --params '{"message":"Hello!"}'

# Broadcast message
python cli.py --command broadcast --message "Hello everyone"
```

---

## 🏗️ Architecture

```
┌─────────────────────┐
│  Management UI      │  Browser (http://localhost:3000)
│  (HTML/CSS/JS)      │
└──────────┬──────────┘
           │ HTTP/REST
           ▼
┌─────────────────────┐
│  Node.js Web API    │  Port 3000
│  • Plugin Upload    │
│  • Enable/Disable   │
│  • Kill-Switch      │
└──────────┬──────────┘
           │ File-based IPC
           │ (.enabled flags)
           ▼
┌─────────────────────┐
│  C++ WebSocket      │  Port 9000
│  • Client Registry  │
│  • Message Router   │
│  • Plugin Loader    │
└──────────┬──────────┘
           │ WebSocket
           ▼
┌─────────────────────┐
│  Client Apps        │
│  (Python/JS/etc)    │
└─────────────────────┘
```

---

## 🔌 Plugin System

### How Plugins Work

1. **Upload:** Admin uploads a compiled plugin (`.so`, `.dll`, or `.dylib`) with a `manifest.json`
2. **Enable:** Admin enables the plugin via UI
3. **Load:** C++ server detects `.enabled` flag and loads the plugin (within 2 seconds)
4. **Invoke:** Clients send `plugin_command` messages to execute plugin functions
5. **Disable:** Admin disables, server unloads plugin dynamically

### Creating Your Own Plugin

```cpp
// my_plugin.cpp
extern "C" const char* cmd_greet(const char* context) {
    return "{\"status\":\"ok\",\"result\":\"Hello from my plugin!\"}";
}
```

**manifest.json:**
```json
{
  "manifest_version": "1.0",
  "plugin_id": "my-plugin",
  "plugin_name": "My First Plugin",
  "plugin_version": "1.0.0",
  "commands": [
    {
      "name": "greet",
      "description": "Returns a greeting"
    }
  ]
}
```

**Build:**
```bash
g++ -shared -fPIC -o my_plugin.so my_plugin.cpp
```

See `server/plugins/examples/echo-plugin/` for a complete example.

---

## 📚 Documentation

### For Operators
- **[Operator Guide](specs/001-websocket-plugin-server/OPERATOR_GUIDE.md)** - Complete deployment, monitoring, and troubleshooting guide (1000+ lines)
- **[Integration Testing](specs/001-websocket-plugin-server/INTEGRATION_TEST_GUIDE.md)** - End-to-end test procedures

### For Developers
- **[Feature Specification](specs/001-websocket-plugin-server/spec.md)** - Business requirements
- **[Technical Plan](specs/001-websocket-plugin-server/plan.md)** - Architecture and design
- **[API Contracts](specs/001-websocket-plugin-server/contracts/)** - OpenAPI specs, schemas
- **[Data Model](specs/001-websocket-plugin-server/data-model.md)** - Entity relationships
- **[Client Usage Guide](client/python-client/README.md)** - Interactive and CLI client documentation

### For Contributors
- **[Tasks](specs/001-websocket-plugin-server/tasks.md)** - Implementation task breakdown
- **[Changelog](specs/001-websocket-plugin-server/CHANGELOG.md)** - Development history

---

## 🔐 Security

### Authentication

Management API uses HTTP Basic Authentication. **Always use HTTPS in production!**

```bash
curl -u admin:password http://localhost:3000/api/plugins
```

### Kill-Switch

Emergency plugin disable via API or UI:

```bash
# Disable all plugins immediately
curl -X POST http://localhost:3000/api/admin/kill-switch/set \
  -u admin:password \
  -H "Content-Type: application/json" \
  -d '{"disabled":true}'
```

### Security Checklist (Production)

- [ ] Enable HTTPS/TLS (use nginx reverse proxy)
- [ ] Use strong passwords (20+ characters)
- [ ] Configure firewall rules (restrict port 3000 to internal network)
- [ ] Enable log rotation
- [ ] Review and restrict plugin upload permissions
- [ ] Monitor audit logs for suspicious activity

**⚠️ Important:** Plugins run in-process with full server privileges. Only upload trusted plugins. See [Plugin Isolation Plan](specs/001-websocket-plugin-server/PLUGIN_ISOLATION_PLAN.md) for future sandboxing.

---

## 📊 API Endpoints

### Plugin Management

| Method | Endpoint | Description |
|--------|----------|-------------|
| `POST` | `/api/plugins/upload` | Upload plugin binary + manifest |
| `GET` | `/api/plugins` | List all plugins |
| `GET` | `/api/plugins/:id` | Get plugin details |
| `POST` | `/api/plugins/:id/enable` | Enable plugin |
| `POST` | `/api/plugins/:id/disable` | Disable plugin |
| `DELETE` | `/api/plugins/:id` | Remove plugin |

### Administration

| Method | Endpoint | Description |
|--------|----------|-------------|
| `GET` | `/api/admin/kill-switch` | Get kill-switch status |
| `POST` | `/api/admin/kill-switch/toggle` | Toggle kill-switch |
| `POST` | `/api/admin/kill-switch/set` | Set kill-switch state |

### Commands Registry

| Method | Endpoint | Description |
|--------|----------|-------------|
| `GET` | `/api/commands` | List all available commands (including plugin commands) |

Full API specification: [OpenAPI YAML](specs/001-websocket-plugin-server/contracts/openapi.yaml)

---

## 🧪 Testing

### Interactive Testing (Recommended)

Start the interactive client for manual testing:

```bash
cd client/python-client
python interactive_client.py --host localhost --port 9000
```

**Test Workflow:**
1. Type `/register MyName` to register
2. Type `/help` to see all available commands
3. Try `/broadcast Hello!` to send a message
4. Test plugins with `/plugin echo-plugin echo {"message":"test"}`

### Unit Tests (Web Server)

```bash
cd server/web
npm test
```

**Tests:**
- Manifest validation (2 tests)
- Rate limiting (2 tests)
- Kill-switch API (2 tests)

### Integration Tests

```bash
cd server/socket/tests
python3 plugin_integration_test.py
```

**Prerequisites:**
1. WebSocket server running on port 9000
2. Web server running on port 3000
3. Echo plugin uploaded and enabled

See [Integration Test Guide](specs/001-websocket-plugin-server/INTEGRATION_TEST_GUIDE.md) for detailed procedures.

---

## 🛠️ Configuration

### Environment Variables (Web Server)

| Variable | Default | Description |
|----------|---------|-------------|
| `PORT` | 3000 | HTTP server port |
| `ADMIN_USERNAME` | admin | Basic auth username |
| `ADMIN_PASSWORD` | (required) | Basic auth password |
| `MAX_PLUGIN_SIZE_MB` | 50 | Max plugin file size |
| `NODE_ENV` | development | Environment mode |

### Command Line Options (Socket Server)

```bash
./socket-server --port 9000
```

| Option | Default | Description |
|--------|---------|-------------|
| `--port PORT` | 9000 | WebSocket server port |
| `--help` | - | Show help message |

---

## 📈 Performance

### Target Metrics

- **Message Latency:** p95 < 250ms (up to 50 concurrent clients)
- **Plugin Enable Time:** < 2 seconds
- **Memory Usage:** ~10MB per plugin process (future isolation)
- **Throughput:** 1000+ messages/second

### Monitoring

Logs are stored in:
- Web audit: `server/web/logs/audit.log`
- Web errors: `server/web/logs/errors.log`
- Socket audit: `server/socket/build/logs/socket_audit.log`
- Socket errors: `server/socket/build/logs/socket_errors.log`

All logs use JSON Lines format for easy parsing.

---

## 🐛 Troubleshooting

### Plugin Won't Load

**Problem:** Plugin shows "uploaded" but not "enabled"

**Solution:**
1. Wait 2 seconds for polling cycle
2. Check `.enabled` flag exists: `ls -la server/plugins/my-plugin/.enabled`
3. Check socket server logs: `tail -f server/socket/build/logs/socket_audit.log`
4. Verify plugin architecture matches server (x86_64)

### "Plugin System Disabled" Error

**Problem:** Clients receive error when invoking commands

**Solution:** Disable kill-switch
```bash
curl -X POST http://localhost:3000/api/admin/kill-switch/set \
  -u admin:password \
  -H "Content-Type: application/json" \
  -d '{"disabled":false}'
```

### Port Already in Use

**Problem:** `Error: Address already in use`

**Solution:**
```bash
# Find process using port 9000
lsof -i :9000  # Linux/Mac
netstat -ano | findstr :9000  # Windows

# Kill process
kill -9 <PID>
```

More solutions: [Operator Guide - Troubleshooting](specs/001-websocket-plugin-server/OPERATOR_GUIDE.md#troubleshooting)

---

## 🗺️ Roadmap

### Completed ✅
- [x] WebSocket server with client registry
- [x] Dynamic plugin loading (dlopen-based)
- [x] Web management API
- [x] Plugin management UI
- [x] Audit logging
- [x] Kill-switch mechanism
- [x] Example echo plugin

### In Progress 🔄
- [ ] Performance harness and benchmarking (T012B)
- [ ] C++ rate limiting (T012C)

### Planned 📋
- [ ] Helper-process plugin isolation (4-5 weeks)
- [ ] TLS/HTTPS for WebSocket connections
- [ ] Plugin versioning and updates
- [ ] Plugin marketplace
- [ ] Role-based access control (RBAC)

See [Plugin Isolation Plan](specs/001-websocket-plugin-server/PLUGIN_ISOLATION_PLAN.md) for security enhancements.

---

## 🤝 Contributing

### Development Setup

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Make changes and test
4. Commit with clear messages: `git commit -m "Add feature X"`
5. Push and create pull request

### Code Style

- **C++:** Follow Google C++ Style Guide
- **JavaScript:** ESLint with Airbnb config
- **Documentation:** Markdown with proper headers

### Testing Requirements

- All new features must include tests
- Unit tests for business logic
- Integration tests for end-to-end flows
- Performance tests for critical paths

---

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

---

## 🙏 Acknowledgments

- **WebSocket Protocol:** RFC 6455
- **Plugin Architecture:** Inspired by Nginx modules and VSCode extensions
- **Security Design:** OWASP guidelines and secure coding practices

---

## 📞 Support

- **Documentation:** [specs/001-websocket-plugin-server/](specs/001-websocket-plugin-server/)
- **Issues:** Create a GitHub issue with detailed description
- **Security:** Report security vulnerabilities to security@example.com

---

## 🔗 Related Projects

- **Interactive Client:** `client/python-client/interactive_client.py` - REPL interface for real-time interaction
- **CLI Client:** `client/python-client/cli.py` - Command-line tool for scripting
- **Client Documentation:** [client/python-client/README.md](client/python-client/README.md) - Complete usage guide
- **Echo Plugin Example:** `server/plugins/examples/echo-plugin/`
- **Add Plugin Example:** `server/plugins/examples/add-plugin/`
- **API Contracts:** `specs/001-websocket-plugin-server/contracts/`

---

**Built with ❤️ by the Platform Engineering Team**

**Version:** 1.0.0 | **Last Updated:** 2025-10-22

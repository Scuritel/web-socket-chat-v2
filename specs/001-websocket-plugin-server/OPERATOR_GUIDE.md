# WebSocket Plugin Server - Operator Guide

## Table of Contents
1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Deployment](#deployment)
4. [Configuration](#configuration)
5. [Plugin Management](#plugin-management)
6. [Security](#security)
7. [Monitoring & Logging](#monitoring--logging)
8. [Troubleshooting](#troubleshooting)
9. [Performance Tuning](#performance-tuning)
10. [Backup & Recovery](#backup--recovery)

---

## Overview

The WebSocket Plugin Server is a real-time messaging system with dynamic plugin loading capabilities. It consists of three main components:

- **C++ WebSocket Server** (`server/socket/`): Handles WebSocket connections, message routing, and plugin execution
- **Node.js Management API** (`server/web/`): Provides REST API for plugin upload, enable/disable, and administration
- **Python Client** (`client/python-client/`): Reference implementation for connecting to the server

### Key Features
- Real-time WebSocket messaging with client registration
- Dynamic plugin loading without server restart
- Web-based plugin management interface
- Emergency kill-switch for plugin system
- Comprehensive audit logging
- Basic authentication for management endpoints

---

## Architecture

### Component Overview

```
┌─────────────────────────────────────────────────────────────┐
│                    Client Applications                       │
│  (WebSocket connections on port 9000)                       │
└──────────────────────────┬──────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│              C++ WebSocket Server (socket-server)            │
│  • Client Registry                                           │
│  • Message Router                                            │
│  • Plugin Loader (dlopen-based)                             │
│  • Plugin Manager (monitors .enabled flags)                 │
│  • Kill-Switch enforcer                                      │
└──────────────────────────┬──────────────────────────────────┘
                           │
                           │ File-based IPC
                           │ (.enabled flags, metadata.json)
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│        Node.js Management API (port 3000)                    │
│  • Plugin Upload Endpoint                                    │
│  • Enable/Disable Endpoints                                  │
│  • Kill-Switch API                                           │
│  • Management UI (HTML/JS)                                   │
└──────────────────────────────────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│              Filesystem Storage                              │
│  server/libraries/<plugin-id>/                              │
│    ├── plugin.so (or .dll, .dylib)                          │
│    ├── manifest.json                                         │
│    ├── metadata.json                                         │
│    └── .enabled (flag file)                                 │
└──────────────────────────────────────────────────────────────┘
```

### Data Flow

1. **Plugin Upload**: Admin uploads `.so` + `manifest.json` via web UI → stored in `server/libraries/<plugin-id>/`
2. **Plugin Enable**: Admin enables plugin → web API creates `.enabled` flag file
3. **Plugin Detection**: C++ PluginManager polls every 2 seconds, detects `.enabled` flag, loads plugin
4. **Command Invocation**: Client sends `plugin_command` → C++ server checks kill-switch → executes plugin function → returns result
5. **Plugin Disable**: Admin disables → web API removes `.enabled` flag → C++ detects and unloads plugin

---

## Deployment

### Prerequisites

**C++ Server:**
- C++17 compiler (g++ 7+, clang++ 5+)
- CMake 3.15+
- POSIX-compatible OS (Linux, macOS, Cygwin on Windows)
- pthread library
- dl library (dynamic loading)

**Web Server:**
- Node.js 18+ with npm
- Express 4.18+
- 200MB disk space for dependencies

**Network:**
- Port 9000 (WebSocket server, can be configured)
- Port 3000 (Management API, can be configured)
- Firewall rules allowing inbound connections

### Installation Steps

#### 1. Build C++ WebSocket Server

```bash
cd server/socket
mkdir build && cd build
cmake ..
make

# Verify build
./socket-server --help
```

#### 2. Install Web Server Dependencies

```bash
cd server/web
npm install

# Verify installation
npm test
```

#### 3. Configure Environment

Create `server/web/.env`:

```env
# Server configuration
PORT=3000
NODE_ENV=production

# Basic auth credentials (CHANGE THESE!)
ADMIN_USERNAME=admin
ADMIN_PASSWORD=change_me_in_production

# File upload limits
MAX_PLUGIN_SIZE_MB=50

# Logging
LOG_LEVEL=info
```

#### 4. Start Services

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

#### 5. Verify Installation

```bash
# Check WebSocket server
curl http://localhost:9000/health  # Should timeout (WebSocket only)

# Check Management API
curl http://localhost:3000/api/plugins -u admin:your_password
# Should return: {"plugins":[]}
```

### Production Deployment

#### Using systemd (Linux)

**WebSocket Server Service** (`/etc/systemd/system/websocket-server.service`):

```ini
[Unit]
Description=WebSocket Plugin Server
After=network.target

[Service]
Type=simple
User=websocket
WorkingDirectory=/opt/websocket-server/socket/build
ExecStart=/opt/websocket-server/socket/build/socket-server --port 9000
Restart=on-failure
RestartSec=10s

[Install]
WantedBy=multi-user.target
```

**Web Management Service** (`/etc/systemd/system/websocket-mgmt.service`):

```ini
[Unit]
Description=WebSocket Management API
After=network.target

[Service]
Type=simple
User=websocket
WorkingDirectory=/opt/websocket-server/web
Environment="NODE_ENV=production"
ExecStart=/usr/bin/node src/server.js
Restart=on-failure
RestartSec=10s

[Install]
WantedBy=multi-user.target
```

Enable and start:

```bash
sudo systemctl enable websocket-server websocket-mgmt
sudo systemctl start websocket-server websocket-mgmt
sudo systemctl status websocket-server websocket-mgmt
```

#### Using Docker (Recommended)

```dockerfile
# Dockerfile for WebSocket Server
FROM ubuntu:22.04
RUN apt-get update && apt-get install -y build-essential cmake g++ git
COPY server/socket /app/socket
WORKDIR /app/socket/build
RUN cmake .. && make
EXPOSE 9000
CMD ["./socket-server", "--port", "9000"]
```

```dockerfile
# Dockerfile for Management API
FROM node:18-alpine
COPY server/web /app
WORKDIR /app
RUN npm ci --only=production
EXPOSE 3000
CMD ["node", "src/server.js"]
```

**docker-compose.yml:**

```yaml
version: '3.8'
services:
  websocket-server:
    build:
      context: .
      dockerfile: Dockerfile.socket
    ports:
      - "9000:9000"
    volumes:
      - plugin-storage:/app/libraries
    restart: unless-stopped

  management-api:
    build:
      context: .
      dockerfile: Dockerfile.web
    ports:
      - "3000:3000"
    volumes:
      - plugin-storage:/app/libraries
      - ./server/web/data:/app/data
      - ./server/web/logs:/app/logs
    environment:
      - ADMIN_USERNAME=${ADMIN_USERNAME}
      - ADMIN_PASSWORD=${ADMIN_PASSWORD}
    restart: unless-stopped

volumes:
  plugin-storage:
```

---

## Configuration

### WebSocket Server Options

```bash
./socket-server [OPTIONS]

Options:
  --port PORT     Listen port (default: 9000)
  --help          Show help message
```

### Web Server Environment Variables

| Variable | Default | Description |
|----------|---------|-------------|
| `PORT` | 3000 | HTTP server port |
| `ADMIN_USERNAME` | admin | Basic auth username |
| `ADMIN_PASSWORD` | (none) | Basic auth password (REQUIRED) |
| `MAX_PLUGIN_SIZE_MB` | 50 | Max plugin file size |
| `NODE_ENV` | development | Environment (development/production) |
| `LOG_LEVEL` | info | Logging verbosity (error/warn/info/debug) |

### Plugin Configuration

Each plugin requires a `manifest.json`:

```json
{
  "manifest_version": "1.0",
  "plugin_id": "example-plugin",
  "plugin_name": "Example Plugin",
  "plugin_version": "1.0.0",
  "commands": [
    {
      "name": "example_cmd",
      "description": "Does something",
      "input_schema": {
        "type": "object",
        "properties": {
          "message": {"type": "string"}
        }
      },
      "output_schema": {
        "type": "object",
        "properties": {
          "result": {"type": "string"}
        }
      }
    }
  ]
}
```

---

## Plugin Management

### Uploading Plugins

**Via Web UI:**
1. Navigate to `http://localhost:3000/pages/plugins/`
2. Enter credentials (admin/your_password)
3. Click "Upload Plugin"
4. Select `.so` file and `manifest.json`
5. Click "Upload"

**Via cURL:**
```bash
curl -X POST http://localhost:3000/api/plugins/upload \
  -u admin:your_password \
  -F "plugin=@path/to/plugin.so" \
  -F "manifest=@path/to/manifest.json"
```

### Enabling/Disabling Plugins

**Via Web UI:**
- Click "Enable" or "Disable" button on plugin card

**Via API:**
```bash
# Enable
curl -X POST http://localhost:3000/api/plugins/my-plugin/enable \
  -u admin:your_password

# Disable
curl -X POST http://localhost:3000/api/plugins/my-plugin/disable \
  -u admin:your_password
```

**Note:** Plugins take up to 2 seconds to load/unload after enable/disable (polling interval).

### Removing Plugins

**Warning:** Plugins must be disabled before removal.

```bash
curl -X DELETE http://localhost:3000/api/plugins/my-plugin \
  -u admin:your_password
```

### Listing Plugins

```bash
curl http://localhost:3000/api/plugins -u admin:your_password
```

Response:
```json
{
  "plugins": [
    {
      "plugin_id": "echo-plugin",
      "plugin_name": "Echo Plugin",
      "plugin_version": "1.0.0",
      "status": "enabled",
      "uploaded_at": "2025-10-22T10:30:00Z",
      "enabled_at": "2025-10-22T10:31:00Z",
      "commands": ["echo", "uppercase", "reverse"]
    }
  ]
}
```

---

## Security

### Authentication

Management API uses HTTP Basic Authentication:

```bash
curl -u username:password http://localhost:3000/api/plugins
```

**Production Requirements:**
1. Use strong passwords (20+ characters, mixed case, numbers, symbols)
2. Enable HTTPS/TLS (required for Basic Auth)
3. Rotate credentials quarterly
4. Use environment variables (never commit passwords)

### TLS/HTTPS Setup

**Using nginx as reverse proxy:**

```nginx
server {
    listen 443 ssl;
    server_name mgmt.example.com;

    ssl_certificate /path/to/cert.pem;
    ssl_certificate_key /path/to/key.pem;

    location / {
        proxy_pass http://localhost:3000;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
    }
}
```

### Plugin Security

**Risk Assessment:**
- Plugins run in-process with full server privileges
- Malicious plugins can crash the server or access memory
- No sandboxing in MVP (see T031 for isolation roadmap)

**Mitigations:**
1. Only upload trusted plugins
2. Review plugin source code before deployment
3. Use kill-switch to disable plugins during incidents
4. Monitor audit logs for suspicious activity
5. Run server with minimal OS privileges
6. Consider future helper-process isolation (T031)

### Network Security

**Firewall Rules:**
```bash
# Allow WebSocket connections
sudo ufw allow 9000/tcp

# Restrict management API to internal network
sudo ufw allow from 192.168.1.0/24 to any port 3000
```

### File Permissions

```bash
# Server user should own plugin directories
sudo chown -R websocket:websocket /opt/websocket-server

# Restrict write access
chmod 750 /opt/websocket-server/libraries
chmod 640 /opt/websocket-server/web/.env
```

---

## Monitoring & Logging

### Log Files

| File | Location | Contents |
|------|----------|----------|
| Web Audit Log | `server/web/logs/audit.log` | Plugin uploads, enable/disable, kill-switch |
| Web Error Log | `server/web/logs/errors.log` | Web server errors |
| Socket Audit Log | `server/socket/build/logs/socket_audit.log` | Command invocations, plugin load/unload |
| Socket Error Log | `server/socket/build/logs/socket_errors.log` | C++ server errors |

### Log Format

JSON Lines format (one JSON object per line):

```json
{"timestamp":"2025-10-22T10:30:45","level":"INFO","category":"PLUGIN_UPLOAD","message":"Plugin uploaded","plugin_id":"echo-plugin","uploader_ip":"192.168.1.100","checksum":"a1b2c3d4...","plugin_name":"Echo Plugin","plugin_version":"1.0.0","commands":["echo","uppercase","reverse"]}
```

### Monitoring Metrics

**Key Performance Indicators:**
- WebSocket connections (target: < 100 concurrent)
- Message latency (target: p95 < 250ms)
- Plugin command success rate (target: > 99%)
- Memory usage (monitor for leaks)
- CPU usage (should be < 50% under normal load)

**Monitoring Commands:**
```bash
# Check server processes
ps aux | grep socket-server
ps aux | grep node

# Monitor connections
netstat -an | grep :9000 | wc -l

# Watch logs in real-time
tail -f server/web/logs/audit.log | jq .
tail -f server/socket/build/logs/socket_audit.log | jq .
```

### Log Rotation

**logrotate configuration** (`/etc/logrotate.d/websocket-server`):

```
/opt/websocket-server/web/logs/*.log
/opt/websocket-server/socket/build/logs/*.log {
    daily
    rotate 30
    compress
    delaycompress
    notifempty
    missingok
    create 0640 websocket websocket
    postrotate
        systemctl reload websocket-mgmt || true
        systemctl reload websocket-server || true
    endscript
}
```

---

## Troubleshooting

### Common Issues

#### 1. Plugin Won't Load

**Symptoms:** Plugin shows "uploaded" but not "enabled" in UI

**Diagnosis:**
```bash
# Check .enabled flag exists
ls -la server/libraries/my-plugin/.enabled

# Check socket server logs
tail -f server/socket/build/logs/socket_audit.log | grep "my-plugin"
```

**Solutions:**
- Wait 2 seconds for polling cycle
- Check plugin binary is correct architecture (x86_64, not ARM)
- Verify manifest.json is valid JSON
- Check for missing symbols in plugin:
  ```bash
  nm -D server/libraries/my-plugin/plugin.so | grep cmd_
  ```

#### 2. "Plugin System Disabled" Error

**Symptoms:** Clients receive `{"error":"Plugin system is currently disabled"}`

**Cause:** Kill-switch is active

**Solution:**
```bash
# Check kill-switch status
curl http://localhost:3000/api/admin/kill-switch -u admin:password

# Disable kill-switch
curl -X POST http://localhost:3000/api/admin/kill-switch/set \
  -u admin:password \
  -H "Content-Type: application/json" \
  -d '{"disabled":false}'
```

#### 3. Authentication Failures

**Symptoms:** 401 Unauthorized errors

**Diagnosis:**
```bash
# Check logs
tail server/web/logs/audit.log | grep AUTH_FAILURE
```

**Solutions:**
- Verify credentials in `.env` file
- Check for URL encoding issues in username/password
- Ensure Basic Auth header is properly formatted

#### 4. High Memory Usage

**Symptoms:** Server memory grows over time

**Diagnosis:**
```bash
# Monitor memory per process
top -p $(pgrep socket-server)

# Check plugin count
curl http://localhost:3000/api/plugins -u admin:password | jq '.plugins | length'
```

**Solutions:**
- Restart server during maintenance window
- Disable unused plugins
- Check for memory leaks in custom plugins
- Monitor for misbehaving plugins in logs

#### 5. WebSocket Connection Refused

**Symptoms:** Clients can't connect to port 9000

**Diagnosis:**
```bash
# Check if server is running
ps aux | grep socket-server

# Check port is listening
netstat -tuln | grep 9000

# Test connection locally
curl telnet://localhost:9000
```

**Solutions:**
- Start WebSocket server: `./socket-server --port 9000`
- Check firewall rules: `sudo ufw status`
- Verify port not already in use: `lsof -i :9000`

---

## Performance Tuning

### Operating System Limits

Increase file descriptor limits for high connection counts:

```bash
# /etc/security/limits.conf
websocket soft nofile 4096
websocket hard nofile 8192
```

### C++ Server Tuning

**CMakeLists.txt optimization flags:**
```cmake
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")
```

Rebuild with optimizations:
```bash
cd server/socket/build
cmake .. -DCMAKE_BUILD_TYPE=Release
make clean && make
```

### Web Server Tuning

**Node.js environment:**
```bash
# Increase memory limit for high plugin counts
export NODE_OPTIONS="--max-old-space-size=4096"

# Enable production mode
export NODE_ENV=production
```

### Plugin Polling Interval

Default: 2 seconds

To adjust, edit `server/socket/src/plugin_manager.cpp`:
```cpp
std::this_thread::sleep_for(std::chrono::seconds(2));  // Change to 1 or 5
```

Rebuild required after changes.

---

## Backup & Recovery

### What to Backup

1. **Plugin Binaries:** `server/libraries/*/plugin.so`
2. **Plugin Manifests:** `server/libraries/*/manifest.json`
3. **Plugin Metadata:** `server/libraries/*/metadata.json`
4. **Configuration:** `server/web/.env`
5. **Kill-Switch State:** `server/web/data/kill_switch.json`
6. **Audit Logs:** `server/web/logs/audit.log`, `server/socket/build/logs/*.log`

### Backup Script

```bash
#!/bin/bash
# backup-websocket-server.sh

BACKUP_DIR="/backups/websocket-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$BACKUP_DIR"

# Backup plugins and configuration
tar czf "$BACKUP_DIR/plugins.tar.gz" server/libraries/
cp server/web/.env "$BACKUP_DIR/"
cp server/web/data/kill_switch.json "$BACKUP_DIR/" 2>/dev/null || true

# Backup logs (last 7 days)
find server/web/logs/ -name "*.log" -mtime -7 -exec cp {} "$BACKUP_DIR/" \;
find server/socket/build/logs/ -name "*.log" -mtime -7 -exec cp {} "$BACKUP_DIR/" \;

echo "Backup complete: $BACKUP_DIR"
```

Run daily via cron:
```bash
0 2 * * * /opt/websocket-server/backup-websocket-server.sh
```

### Recovery Procedure

```bash
# Stop services
sudo systemctl stop websocket-server websocket-mgmt

# Restore plugins
tar xzf /backups/websocket-YYYYMMDD-HHMMSS/plugins.tar.gz -C /opt/websocket-server/

# Restore configuration
cp /backups/websocket-YYYYMMDD-HHMMSS/.env /opt/websocket-server/web/
cp /backups/websocket-YYYYMMDD-HHMMSS/kill_switch.json /opt/websocket-server/web/data/

# Restart services
sudo systemctl start websocket-server websocket-mgmt
```

---

## Emergency Procedures

### Kill-Switch Activation

**When to Use:**
- Suspected malicious plugin
- Plugin causing crashes
- Security incident in progress

**Procedure:**
```bash
# Activate kill-switch (blocks all plugin commands)
curl -X POST http://localhost:3000/api/admin/kill-switch/set \
  -u admin:password \
  -H "Content-Type: application/json" \
  -d '{"disabled":true}'

# Verify (should return {"disabled":true})
curl http://localhost:3000/api/admin/kill-switch -u admin:password

# Check logs for blocked commands
tail -f server/socket/build/logs/socket_audit.log | grep "Kill-switch"
```

### Emergency Shutdown

```bash
# Stop services immediately
sudo systemctl stop websocket-server websocket-mgmt

# OR kill processes (last resort)
sudo pkill -9 socket-server
sudo pkill -9 -f "node.*server.js"
```

### Incident Response Checklist

1. ☐ Activate kill-switch
2. ☐ Capture current logs: `cp -r logs/ /incident-logs/$(date +%Y%m%d-%H%M%S)/`
3. ☐ Identify suspicious plugin: Review audit log for recent uploads
4. ☐ Disable suspicious plugin via web UI
5. ☐ Remove malicious plugin: `rm -rf server/libraries/suspicious-plugin/`
6. ☐ Verify no other compromised plugins
7. ☐ Review authentication logs for unauthorized access
8. ☐ Change admin credentials
9. ☐ Deactivate kill-switch after remediation
10. ☐ Post-incident review: Document findings

---

## Appendix

### Plugin Development Guide

See `server/libraries/examples/echo-plugin/README.md` for plugin development instructions.

**Quick Start:**
```cpp
extern "C" const char* cmd_my_command(const char* context) {
    return "{\"status\":\"ok\",\"result\":\"Hello from plugin\"}";
}
```

### API Reference

Full OpenAPI specification: `specs/001-websocket-plugin-server/contracts/openapi.yaml`

### Support & Contacts

- **Documentation:** `specs/001-websocket-plugin-server/README.md`
- **Issue Tracking:** [GitHub Issues](https://github.com/yourorg/websocket-plugin-server/issues)
- **Security Issues:** security@example.com

### Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0.0 | 2025-10-22 | Initial release with plugin system, kill-switch, audit logging |

---

**Document Version:** 1.0  
**Last Updated:** 2025-10-22  
**Maintained By:** Platform Engineering Team

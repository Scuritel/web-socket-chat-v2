# WebSocket Plugin Server + Client

Feature branch: `001-websocket-plugin-server`

## Overview

This feature implements a WebSocket-based chat system with dynamic plugin loading:
- **Web management server** (`server/web/`): Node.js + Express + Vite UI for plugin uploads and lifecycle
- **WebSocket server** (`server/socket/`): C++ high-performance server that loads `.so` plugins dynamically
- **Python client** (`client/python-client/`): Client for connecting, registering, and invoking commands

## Quick Links

- [Specification](spec.md)
- [Implementation Plan](plan.md)
- [Tasks](tasks.md)
- [Quickstart](quickstart.md)
- [Data Model](data-model.md)
- [API Contracts](contracts/)

## Current Status

**Implemented:**
- ✅ Commands registry and `/api/commands` endpoint
- ✅ Manifest schema and validation
- ✅ Kill-switch API with persistence (web-side)
- ✅ Rate-limiting middleware (web-side)
- ✅ Web server tests passing

**In Progress:**
- 🔄 C++ WebSocket server (Phase 3)
- 🔄 Plugin loader and runtime (Phase 4)
- 🔄 Management UI (Phase 5)

**Pending:**
- ⏳ Kill-switch enforcement in C++ runtime
- ⏳ Performance harness and CI
- ⏳ Operator documentation

See [tasks.md](tasks.md) for detailed task breakdown.

## Development

### Web Server
```bash
cd server/web
npm install
npm test
npm start
```

### Socket Server (when implemented)
```bash
cd server/socket
mkdir build && cd build
cmake .. && make
./socket-server --port 9000
```

### Python Client
```bash
cd client/python-client
python -m venv .venv
source .venv/bin/activate  # Windows: .venv\Scripts\activate
pip install -r requirements.txt
python help.py
```

## Testing

Run all web tests:
```bash
cd server/web
npm test
```

## Security

See [checklists/security.md](checklists/security.md) for security validation checklist.

## License

[Project License]

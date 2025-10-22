# quickstart.md

This quickstart explains how to run the MVP locally (Linux x86_64). All commands assume a bash-compatible shell.

## 1) Web server (Node.js + Express)

1. cd server/web
2. npm install
3. npm run dev (Vite) or npm start (production)

The web server runs on port 3000 by default and exposes the management UI and upload endpoints.

## 2) WebSocket server (C++)

1. cd server/socket
2. mkdir build && cd build
3. cmake .. && make
4. ./socket-server --port 9000 --libraries ./../libraries

## 3) Python client

1. cd client/python-client
2. python -m venv .venv; . .venv/bin/activate
3. pip install -r requirements.txt
4. python client.py --host 127.0.0.1 --port 9000

## Notes
- Plugins must be compiled for Linux x86_64 and placed into `server/libraries/<plugin-id>/` with `plugin.so` and `manifest.json`.
- The server supports a `help` command which lists available commands served by the server.

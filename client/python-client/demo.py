#!/usr/bin/env python3
"""
Quick demo of the Interactive WebSocket Client
Shows basic commands and usage patterns
"""

print("""
╔═══════════════════════════════════════════════════════════════╗
║   WebSocket Plugin Server - Interactive Client Demo          ║
╚═══════════════════════════════════════════════════════════════╝

This demo shows you how to use the interactive client.

PREREQUISITES:
--------------
1. WebSocket server running on port 9000
   cd server/socket/build
   ./socket-server --port 9000

2. Web management API running on port 3000
   cd server/web
   npm start

3. Python websockets library installed
   pip install websockets


STARTING THE CLIENT:
--------------------
python interactive_client.py [--host HOST] [--port PORT]

Default: localhost:9000


BASIC COMMANDS:
---------------

1. Register (required first step):
   /register [display_name]
   
   Examples:
   /register
   /register Alice
   /register Bot-123

2. Send broadcast message:
   /broadcast <message>
   
   Examples:
   /broadcast Hello everyone!
   /bc Testing 123

3. Send direct message:
   /dm <target_id> <message>
   
   Examples:
   /dm client-abc123 Private message
   /direct other-client Hello there

4. Execute plugin command:
   /plugin <plugin_id> <command> [params_json]
   
   Examples:
   /plugin echo-plugin echo {"message":"test"}
   /p math-plugin add {"a":5,"b":3}

5. Show status:
   /status

6. Show help:
   /help
   /?

7. Exit:
   /quit
   /exit


EXAMPLE SESSION:
----------------

$ python interactive_client.py
============================================================
🚀 WebSocket Plugin Server - Interactive Client
============================================================
Connecting to ws://localhost:9000...
✅ Connected to ws://localhost:9000

Type /help to see available commands
Type /quit to exit

[client-abc123]> /register Alice
✅ Registered as: Alice (ID: client-abc123)

[client-abc123]> /broadcast Hello from Alice!
✅ Broadcast sent

[client-abc123]> /plugin echo-plugin echo {"message":"testing"}
✅ Plugin response:
{
  "status": "ok",
  "result": "ECHO: testing"
}

[client-abc123]> /status

📊 Status:
  Connected: ✅ Yes
  Registered: ✅ Yes
  Client ID: client-abc123
  Server: ws://localhost:9000

[client-abc123]> /quit
👋 Goodbye!


RECEIVING MESSAGES:
-------------------
While connected, you'll automatically receive:

• Broadcasts from other clients:
  📢 Broadcast from Alice: Hello everyone!

• Direct messages:
  💬 Direct message from Bob: Hey Alice!


MULTIPLE CLIENTS:
-----------------
Open multiple terminals and run the client in each.
Clients can communicate with each other in real-time!

Terminal 1:
  $ python interactive_client.py
  [client-123]> /register Alice
  [client-123]> /broadcast Hello!

Terminal 2:
  $ python interactive_client.py
  [client-456]> /register Bob
  📢 Broadcast from Alice: Hello!
  [client-456]> /dm client-123 Hi Alice!


TESTING PLUGINS:
----------------
1. Upload and enable a plugin via web UI:
   http://localhost:3000/pages/plugins/

2. Test the plugin:
   [client-abc]> /plugin echo-plugin echo {"message":"test"}
   
3. Try with different parameters:
   [client-abc]> /plugin echo-plugin echo {"message":"Hello World!"}


TROUBLESHOOTING:
----------------

Problem: Connection refused
Solution: Make sure socket server is running on port 9000

Problem: Registration failed
Solution: Use valid client ID (alphanumeric + hyphens only)

Problem: Plugin not found
Solution: Check plugin is enabled in web UI

Problem: Invalid JSON
Solution: Use proper JSON format: {"key":"value"}


FOR MORE INFO:
--------------
See: client/python-client/README.md


Ready to start? Run:
  python interactive_client.py

""")

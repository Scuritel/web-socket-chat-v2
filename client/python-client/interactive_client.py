#!/usr/bin/env python3
"""
Interactive WebSocket Client for Plugin Server
Provides a REPL interface for connecting and sending commands
"""

import argparse
import asyncio
import json
import sys
import uuid
from typing import Optional

import websockets


class InteractiveClient:
    def __init__(self, host: str = "localhost", port: int = 9000):
        self.host = host
        self.port = port
        self.uri = f"ws://{host}:{port}"
        self.websocket: Optional[websockets.WebSocketClientProtocol] = None
        self.client_id = f"client-{uuid.uuid4().hex[:8]}"
        self.registered = False

    async def connect(self):
        """Connect to the WebSocket server"""
        try:
            self.websocket = await websockets.connect(self.uri)
            print(f"✅ Connected to {self.uri}")
            return True
        except Exception as e:
            print(f"❌ Connection failed: {e}")
            return False

    async def send_command(self, command: dict) -> dict:
        """Send a command and wait for response"""
        try:
            await self.websocket.send(json.dumps(command))
            response = await self.websocket.recv()
            return json.loads(response)
        except Exception as e:
            return {"status": "error", "error": str(e)}

    async def register(self, display_name: Optional[str] = None):
        """Register with the server"""
        if not display_name:
            display_name = self.client_id

        command = {
            "command": "register",
            "client_id": self.client_id,
            "display_name": display_name,
        }

        response = await self.send_command(command)

        if response.get("status") == "ok":
            self.registered = True
            print(f"✅ Registered as: {display_name} (ID: {self.client_id})")
        else:
            print(f"❌ Registration failed: {response.get('error', 'Unknown error')}")

        return response

    async def broadcast(self, message: str):
        """Send a broadcast message"""
        if not self.registered:
            print("❌ You must register first! Use: /register")
            return

        command = {"command": "broadcast", "message": message}

        response = await self.send_command(command)
        if response.get("status") == "ok":
            print("✅ Broadcast sent")
        else:
            print(f"❌ Broadcast failed: {response.get('error')}")

    async def direct_message(self, target_id: str, message: str):
        """Send a direct message to another client"""
        if not self.registered:
            print("❌ You must register first! Use: /register")
            return

        command = {
            "command": "direct_message",
            "target_id": target_id,
            "message": message,
        }

        response = await self.send_command(command)
        if response.get("status") == "ok":
            print(f"✅ Direct message sent to {target_id}")
        else:
            print(f"❌ Direct message failed: {response.get('error')}")

    async def plugin_command(self, plugin_id: str, plugin_cmd: str, params: str = "{}"):
        """Execute a plugin command"""
        if not self.registered:
            print("❌ You must register first! Use: /register")
            return

        try:
            params_dict = json.loads(params) if params else {}
        except json.JSONDecodeError:
            print("❌ Invalid JSON parameters")
            return

        command = {
            "command": "plugin_command",
            "plugin_id": plugin_id,
            "plugin_command": plugin_cmd,
            "params": json.dumps(params_dict),
        }

        response = await self.send_command(command)

        if response.get("status") == "ok":
            print("✅ Plugin response:")
            print(json.dumps(response, indent=2))
        else:
            print(f"❌ Plugin command failed: {response.get('error')}")

    async def help_command(self):
        """Get available commands from server"""
        command = {"command": "help"}
        response = await self.send_command(command)

        if response.get("commands"):
            print("\n📋 Available server commands:")
            for cmd in response["commands"]:
                print(f"  • {cmd}")

        self.print_client_help()

    def print_client_help(self):
        """Print client command help"""
        print("\n🔧 Client Commands:")
        print("  /help                              - Show this help message")
        print("  /register [display_name]           - Register with the server")
        print("  /broadcast <message>               - Send message to all clients")
        print("  /dm <target_id> <message>          - Send direct message")
        print("  /plugin <plugin_id> <cmd> [params] - Execute plugin command")
        print("  /status                            - Show connection status")
        print("  /quit                              - Disconnect and exit")
        print("\n📝 Examples:")
        print("  /register Alice")
        print("  /broadcast Hello everyone!")
        print("  /dm client-abc123 Private message")
        print('  /plugin echo-plugin echo {"message":"test"}')
        print()

    async def show_status(self):
        """Show connection and registration status"""
        print("\n📊 Status:")
        print(
            f"  Connected: {'✅ Yes' if self.websocket and not self.websocket.closed else '❌ No'}"
        )
        print(f"  Registered: {'✅ Yes' if self.registered else '❌ No'}")
        print(f"  Client ID: {self.client_id}")
        print(f"  Server: {self.uri}")
        print()

    async def run_interactive(self):
        """Run the interactive REPL"""
        print("=" * 60)
        print("🚀 WebSocket Plugin Server - Interactive Client")
        print("=" * 60)
        print(f"Connecting to {self.uri}...")

        if not await self.connect():
            return

        print("\nType /help to see available commands")
        print("Type /quit to exit\n")

        # Start listening for incoming messages in background
        asyncio.create_task(self.listen_for_messages())

        try:
            while True:
                try:
                    # Get user input
                    user_input = await asyncio.get_event_loop().run_in_executor(
                        None, input, f"[{self.client_id}]> "
                    )

                    if not user_input.strip():
                        continue

                    # Parse command
                    parts = user_input.strip().split(maxsplit=1)
                    command = parts[0].lower()
                    args = parts[1] if len(parts) > 1 else ""

                    # Handle commands
                    if command == "/quit" or command == "/exit":
                        print("👋 Goodbye!")
                        break

                    elif command == "/help" or command == "/?":
                        await self.help_command()

                    elif command == "/register":
                        display_name = args if args else None
                        await self.register(display_name)

                    elif command == "/broadcast" or command == "/bc":
                        if not args:
                            print("❌ Usage: /broadcast <message>")
                        else:
                            await self.broadcast(args)

                    elif command == "/dm" or command == "/direct":
                        parts = args.split(maxsplit=1)
                        if len(parts) < 2:
                            print("❌ Usage: /dm <target_id> <message>")
                        else:
                            await self.direct_message(parts[0], parts[1])

                    elif command == "/plugin" or command == "/p":
                        parts = args.split(maxsplit=2)
                        if len(parts) < 2:
                            print(
                                "❌ Usage: /plugin <plugin_id> <command> [params_json]"
                            )
                        else:
                            plugin_id = parts[0]
                            plugin_cmd = parts[1]
                            params = parts[2] if len(parts) > 2 else "{}"
                            await self.plugin_command(plugin_id, plugin_cmd, params)

                    elif command == "/status":
                        await self.show_status()

                    else:
                        print(f"❌ Unknown command: {command}")
                        print("   Type /help for available commands")

                except KeyboardInterrupt:
                    print("\n👋 Goodbye!")
                    break
                except EOFError:
                    break

        finally:
            if self.websocket:
                await self.websocket.close()
                print("✅ Connection closed")

    async def listen_for_messages(self):
        """Listen for incoming messages from server"""
        try:
            async for message in self.websocket:
                try:
                    data = json.loads(message)

                    # Handle different message types
                    if data.get("type") == "broadcast":
                        sender = data.get("from", "unknown")
                        msg = data.get("message", "")
                        print(f"\n📢 Broadcast from {sender}: {msg}")
                        print(f"[{self.client_id}]> ", end="", flush=True)

                    elif data.get("type") == "direct_message":
                        sender = data.get("from", "unknown")
                        msg = data.get("message", "")
                        print(f"\n💬 Direct message from {sender}: {msg}")
                        print(f"[{self.client_id}]> ", end="", flush=True)

                except json.JSONDecodeError:
                    pass  # Ignore non-JSON messages

        except websockets.exceptions.ConnectionClosed:
            print("\n⚠️  Connection closed by server")


async def main():
    parser = argparse.ArgumentParser(
        description="Interactive WebSocket Client for Plugin Server",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s                           # Connect to localhost:9000
  %(prog)s --host example.com        # Connect to remote host
  %(prog)s --port 8080               # Connect to different port
  %(prog)s -H 192.168.1.100 -p 9000  # Full connection details
        """,
    )

    parser.add_argument(
        "-H",
        "--host",
        default="localhost",
        help="WebSocket server host (default: localhost)",
    )

    parser.add_argument(
        "-p",
        "--port",
        type=int,
        default=9000,
        help="WebSocket server port (default: 9000)",
    )

    args = parser.parse_args()

    client = InteractiveClient(host=args.host, port=args.port)
    await client.run_interactive()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n👋 Goodbye!")
        sys.exit(0)

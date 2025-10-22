#!/usr/bin/env python3
"""
Interactive WebSocket Client for Plugin Server
Provides a REPL interface for testing and sending commands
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
        self.display_name: Optional[str] = None
        self.registered = False
        self.response_queue: asyncio.Queue = asyncio.Queue()
        self.listener_task: Optional[asyncio.Task] = None
        self.keepalive_task: Optional[asyncio.Task] = None
        self.intentional_close = False  # Track if user requested close
        self.plugin_commands = {}  # Maps command name to (plugin_id, command_name)

    def render_template(self, template: str, data: dict) -> str:
        """Render a template with data placeholders"""
        result = template
        for key, value in data.items():
            placeholder = f"{{{key}}}"
            result = result.replace(placeholder, str(value))
        return result

    async def connect(self):
        """Connect to the WebSocket server"""
        try:
            # Increase ping timeout to prevent premature disconnections
            self.websocket = await websockets.connect(
                self.uri,
                ping_interval=20,  # Send ping every 20 seconds
                ping_timeout=60,  # Wait up to 60 seconds for pong
            )
            print(f"✅ Connected to {self.uri}")
            # Start background message listener
            self.listener_task = asyncio.create_task(self.message_listener())
            # Start keepalive task to prevent timeout
            self.keepalive_task = asyncio.create_task(self.keepalive())
            return True
        except Exception as e:
            print(f"❌ Connection failed: {e}")
            return False

    async def keepalive(self):
        """Send ping frames every 30 seconds to keep connection alive"""
        try:
            while True:
                await asyncio.sleep(30)
                if not self.intentional_close:
                    await self.websocket.ping()
        except asyncio.CancelledError:
            pass  # Task cancelled during shutdown
        except Exception:
            pass  # Connection already closed

    async def message_listener(self):
        """Background task that receives all messages and routes them"""
        try:
            async for message in self.websocket:
                try:
                    data = json.loads(message)
                    msg_type = data.get("type")

                    # Route messages based on type
                    # Broadcast/direct message notifications have "type" field
                    # Command responses have "status" field
                    if msg_type == "broadcast":
                        # Display broadcast messages in real-time
                        sender = data.get("from", "unknown")
                        msg = data.get("message", "")
                        print(f"\n📢 Broadcast from {sender}: {msg}")
                        print(f"[{self.get_prompt_name()}]> ", end="", flush=True)
                    elif msg_type == "direct_message":
                        # Display direct messages in real-time
                        sender = data.get("from", "unknown")
                        msg = data.get("message", "")
                        print(f"\n💬 Direct message from {sender}: {msg}")
                        print(f"[{self.get_prompt_name()}]> ", end="", flush=True)
                    elif msg_type == "plugin_event":
                        # Handle plugin lifecycle events
                        event = data.get("event")
                        plugin_name = data.get("plugin_name", "")
                        plugin_id = data.get("plugin_id", "")
                        cmd_count = data.get("command_count", 0)

                        if event == "loaded":
                            print(
                                f"\n🔌 Plugin loaded: {plugin_name} ({cmd_count} commands)"
                            )

                            # Refresh commands in background after small delay
                            # Delay prevents race condition if user types command immediately
                            async def delayed_refresh():
                                await asyncio.sleep(0.5)  # 500ms delay
                                await self.load_plugin_commands(silent=True)

                            asyncio.create_task(delayed_refresh())
                        elif event == "unloaded":
                            print(f"\n🔌 Plugin unloaded: {plugin_name}")
                            # Remove commands from this plugin immediately
                            self.plugin_commands = {
                                cmd: (pid, pcmd)
                                for cmd, (pid, pcmd) in self.plugin_commands.items()
                                if pid != plugin_id
                            }

                        print(f"[{self.get_prompt_name()}]> ", end="", flush=True)
                    else:
                        # All other messages (including command responses) - put in queue
                        # Command responses have "status" field, not "type"
                        await self.response_queue.put(data)

                except json.JSONDecodeError:
                    pass  # Ignore non-JSON messages

        except websockets.exceptions.ConnectionClosed:
            # Only show warning if the user didn't request the close
            if not self.intentional_close:
                print("\n⚠️  Connection closed by server")
                print("   The server may have stopped or your connection timed out.")
                print("   Type /quit to exit, or the client may become unresponsive.")
        except Exception as e:
            print(f"\n⚠️  Listener error: {e}")

    async def send_command(self, command: dict) -> dict:
        """Send a command and wait for response from queue"""
        try:
            await self.websocket.send(json.dumps(command))
            # Wait for response from the message listener's queue
            response = await asyncio.wait_for(self.response_queue.get(), timeout=10.0)
            return response
        except asyncio.TimeoutError:
            return {"status": "error", "error": "Command timeout"}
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
            self.display_name = display_name  # Store display name for prompt
            print(f"✅ Registered as: {display_name} (ID: {self.client_id})")
        else:
            print(f"❌ Registration failed: {response.get('error', 'Unknown error')}")

        return response

    def get_prompt_name(self) -> str:
        """Get the name to display in the prompt"""
        return self.display_name if self.display_name else self.client_id

    async def broadcast(self, message: str):
        """Send a broadcast message"""
        if not self.registered:
            print("❌ You must register first! Use: /register")
            return

        command = {"command": "broadcast", "message": message}

        # Send the broadcast and wait for acknowledgement
        response = await self.send_command(command)

        if response.get("status") == "ok":
            recipients = response.get("recipients", 0)
            print(f"✅ Broadcast sent to {recipients} recipient(s)")
        else:
            print(f"❌ Broadcast failed: {response.get('error', 'Unknown error')}")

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
            # Priority 1: Template-based response (v2.1)
            if "template" in response and "data" in response:
                template = response["template"]
                data = response["data"]
                rendered = self.render_template(template, data)
                print(f"✅ {rendered}")
            # Priority 2: Plain text message (v2.0 backward compatibility)
            elif "message" in response:
                print(f"✅ {response['message']}")
            # Priority 3: Result field (v2.0 backward compatibility)
            elif "result" in response:
                print(f"✅ {response['result']}")
            # Fallback: Unknown format
            else:
                print("✅ Plugin response:")
                print(json.dumps(response, indent=2))
        else:
            print(f"❌ Plugin command failed: {response.get('error')}")

    async def help_command(self):
        """Get available commands from server"""
        command = {"command": "help"}
        response = await self.send_command(command)

        # Display core commands
        if response.get("core_commands"):
            print("\n📋 Core Server Commands:")
            for cmd in response["core_commands"]:
                name = cmd.get("name", "")
                desc = cmd.get("description", "")
                print(f"  • {name:20} - {desc}")

        # Display plugin commands from server
        if response.get("plugins"):
            print("\n🔌 Plugin Commands:")
            for plugin in response["plugins"]:
                plugin_id = plugin.get("id", "")
                plugin_name = plugin.get("name", plugin_id)
                commands = plugin.get("commands", [])

                if commands:
                    print(f"\n  {plugin_name} ({plugin_id}):")
                    for cmd in commands:
                        cmd_name = cmd.get("name", "")
                        cmd_desc = cmd.get("description", "No description")
                        print(f"    /{cmd_name:18} - {cmd_desc}")

                        # Build shortcuts map
                        if cmd_name:
                            self.plugin_commands[cmd_name] = (plugin_id, cmd_name)

        # Fallback: Load plugin commands from management API if server didn't provide them
        if not response.get("plugins"):
            await self.load_plugin_commands()

            if self.plugin_commands:
                print("\n🔌 Available plugin commands:")
                for cmd_name, (plugin_id, _) in self.plugin_commands.items():
                    print(f"  • /{cmd_name} - from {plugin_id}")

        self.print_client_help()

    async def load_plugin_commands(self, silent=False):
        """Load available plugin commands from the server

        Args:
            silent: If True, send help command directly without using response queue.
                   Used for background refreshes to avoid interfering with user commands.
        """
        try:
            if silent:
                # Send help command directly and wait for response in message listener
                # We'll parse it when it arrives, without blocking user commands
                command = {"command": "help"}
                await self.websocket.send(json.dumps(command))
                # The response will be processed by message_listener and put in queue
                # We need to consume it to prevent it from being picked up by a user command
                try:
                    response = await asyncio.wait_for(
                        self.response_queue.get(), timeout=2.0
                    )
                    # Extract plugin commands from response
                    if response.get("plugins"):
                        self.plugin_commands = {}
                        for plugin in response["plugins"]:
                            plugin_id = plugin.get("id", "")
                            commands = plugin.get("commands", [])
                            for cmd in commands:
                                cmd_name = cmd.get("name", "")
                                if cmd_name:
                                    # Map command name to (plugin_id, command_name)
                                    self.plugin_commands[cmd_name] = (
                                        plugin_id,
                                        cmd_name,
                                    )
                except asyncio.TimeoutError:
                    pass  # Timeout is OK for silent refresh
            else:
                # Normal mode - use send_command for user-initiated help
                command = {"command": "help"}
                response = await self.send_command(command)

                # Extract plugin commands from response
                if response.get("plugins"):
                    self.plugin_commands = {}
                    for plugin in response["plugins"]:
                        plugin_id = plugin.get("id", "")
                        commands = plugin.get("commands", [])
                        for cmd in commands:
                            cmd_name = cmd.get("name", "")
                            if cmd_name:
                                # Map command name to (plugin_id, command_name)
                                self.plugin_commands[cmd_name] = (plugin_id, cmd_name)
        except Exception:
            # Silently fail - plugin commands just won't be available as shortcuts
            pass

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

    def show_status(self):
        """Show connection and registration status"""
        # Check if websocket is connected
        is_connected = False
        if self.websocket:
            try:
                # The 'open' property is True if connection is open
                is_connected = not self.websocket.closed
            except AttributeError:
                # Fallback: check if websocket object exists and has state
                try:
                    is_connected = hasattr(self.websocket, "send")
                except Exception:
                    is_connected = False

        print("\n📊 Status:")
        print(f"  Connected: {'✅ Yes' if is_connected else '❌ No'}")
        print(f"  Registered: {'✅ Yes' if self.registered else '❌ No'}")
        print(
            f"  Display Name: {self.display_name if self.display_name else 'Not set'}"
        )
        print(f"  Client ID: {self.client_id}")
        print(f"  Server: {self.uri}")
        if not is_connected and self.websocket:
            print("  ⚠️  Connection was lost. Use /quit and restart the client.")
        print()

    async def run_interactive(self):
        """Run the interactive REPL"""
        print("=" * 60)
        print("🚀 WebSocket Plugin Server - Interactive Client")
        print("=" * 60)
        print(f"Connecting to {self.uri}...")

        if not await self.connect():
            return

        # Load plugin commands for shortcuts
        await self.load_plugin_commands()

        print("\nType /help to see available commands")
        print("Type /quit to exit\n")

        try:
            while True:
                try:
                    # Get user input
                    user_input = await asyncio.get_event_loop().run_in_executor(
                        None, input, f"[{self.get_prompt_name()}]> "
                    )

                    if not user_input.strip():
                        continue

                    # Parse command
                    parts = user_input.strip().split(maxsplit=1)
                    command = parts[0].lower()
                    args = parts[1] if len(parts) > 1 else ""

                    # Handle commands
                    if command == "/quit" or command == "/exit":
                        self.intentional_close = True  # Mark as intentional close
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
                        self.show_status()

                    else:
                        # Check if it's a plugin command shortcut (e.g., /echo)
                        cmd_name = command[1:] if command.startswith("/") else command
                        if cmd_name in self.plugin_commands:
                            plugin_id, plugin_cmd = self.plugin_commands[cmd_name]
                            # Parse args as JSON params
                            params = "{}"
                            if args:
                                # Try to parse as JSON, if fails, wrap in message field
                                try:
                                    json.loads(args)
                                    params = args
                                except json.JSONDecodeError:
                                    # Treat as simple message string
                                    params = json.dumps({"message": args})
                            await self.plugin_command(plugin_id, plugin_cmd, params)
                        else:
                            print(f"❌ Unknown command: {command}")
                            print("   Type /help for available commands")

                except KeyboardInterrupt:
                    print("\n👋 Goodbye!")
                    break
                except EOFError:
                    break

        finally:
            if self.listener_task and not self.listener_task.done():
                self.listener_task.cancel()
            if self.keepalive_task and not self.keepalive_task.done():
                self.keepalive_task.cancel()
            if self.websocket:
                await self.websocket.close()
                print("✅ Connection closed")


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

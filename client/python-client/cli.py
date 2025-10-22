#!/usr/bin/env python3
"""
WebSocket Client CLI for Plugin Server
Supports registration, broadcast, and direct messaging
"""

import argparse
import asyncio
import json
import sys
from typing import Optional

import websockets


class WebSocketClient:
    def __init__(self, host: str, port: int):
        self.host = host
        self.port = port
        self.uri = f"ws://{host}:{port}"
        self.websocket: Optional[websockets.WebSocketClientProtocol] = None
        self.client_id: Optional[str] = None

    async def connect(self):
        """Connect to WebSocket server"""
        try:
            self.websocket = await websockets.connect(self.uri)
            print(f"Connected to {self.uri}")
            return True
        except Exception as e:
            print(f"Connection failed: {e}")
            return False

    async def register(self, client_id: str, display_name: str = ""):
        """Register with the server"""
        message = {
            "command": "register",
            "client_id": client_id,
            "display_name": display_name or client_id,
        }

        await self.websocket.send(json.dumps(message))
        response = await self.websocket.recv()
        result = json.loads(response)

        if result.get("status") == "ok":
            self.client_id = client_id
            print(f"✓ Registered as {client_id}")
            return True
        else:
            print(f"✗ Registration failed: {result.get('error')}")
            return False

    async def broadcast(self, message: str):
        """Send broadcast message"""
        if not self.client_id:
            print("✗ Not registered")
            return

        msg = {"command": "broadcast", "message": message}

        await self.websocket.send(json.dumps(msg))
        response = await self.websocket.recv()
        result = json.loads(response)

        if result.get("status") == "ok":
            recipients = result.get("recipients", 0)
            print(f"✓ Broadcast sent to {recipients} clients")
        else:
            print(f"✗ Broadcast failed: {result.get('error')}")

    async def direct_message(self, target_id: str, message: str):
        """Send direct message"""
        if not self.client_id:
            print("✗ Not registered")
            return

        msg = {"command": "direct_message", "target_id": target_id, "message": message}

        await self.websocket.send(json.dumps(msg))
        response = await self.websocket.recv()
        result = json.loads(response)

        if result.get("status") == "ok":
            print(f"✓ Message sent to {target_id}")
        else:
            print(f"✗ Message failed: {result.get('error')}")

    async def listen(self):
        """Listen for incoming messages"""
        try:
            while True:
                message = await self.websocket.recv()
                data = json.loads(message)

                if data.get("type") == "broadcast":
                    print(
                        f"\n[BROADCAST from {data.get('from')}]: {data.get('message')}"
                    )
                elif data.get("type") == "direct_message":
                    print(f"\n[DM from {data.get('from')}]: {data.get('message')}")
                else:
                    # Response to our command
                    pass
        except websockets.exceptions.ConnectionClosed:
            print("\nConnection closed")
        except Exception as e:
            print(f"\nError: {e}")

    async def interactive_mode(self):
        """Interactive command mode"""
        print("\nInteractive mode. Commands:")
        print("  broadcast <message>  - Send broadcast")
        print("  dm <client_id> <message> - Send direct message")
        print("  quit - Exit")
        print()

        # Start listener task
        listener_task = asyncio.create_task(self.listen())

        try:
            while True:
                try:
                    cmd = await asyncio.get_event_loop().run_in_executor(
                        None, input, f"{self.client_id}> "
                    )

                    if not cmd.strip():
                        continue

                    parts = cmd.strip().split(maxsplit=2)
                    command = parts[0].lower()

                    if command == "quit":
                        break
                    elif command == "broadcast" and len(parts) > 1:
                        await self.broadcast(parts[1])
                    elif command == "dm" and len(parts) > 2:
                        await self.direct_message(parts[1], parts[2])
                    else:
                        print("Invalid command")

                except EOFError:
                    break
        finally:
            listener_task.cancel()

    async def close(self):
        """Close connection"""
        if self.websocket:
            await self.websocket.close()


async def main():
    parser = argparse.ArgumentParser(description="WebSocket Client CLI")
    parser.add_argument("--host", default="127.0.0.1", help="Server host")
    parser.add_argument("--port", type=int, default=9000, help="Server port")
    parser.add_argument("--id", required=True, help="Client ID")
    parser.add_argument("--name", default="", help="Display name")

    args = parser.parse_args()

    client = WebSocketClient(args.host, args.port)

    if not await client.connect():
        return 1

    if not await client.register(args.id, args.name):
        await client.close()
        return 1

    try:
        await client.interactive_mode()
    finally:
        await client.close()

    return 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))

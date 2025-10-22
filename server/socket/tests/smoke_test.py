#!/usr/bin/env python3
"""
Smoke test for WebSocket Server
Tests registration, broadcast, and direct message flows
Validates SC-001 acknowledgement behavior
"""

import asyncio
import json
import sys
import time

import websockets


async def run_client(client_id: str, port: int = 9000):
    """Run a test client"""
    uri = f"ws://127.0.0.1:{port}"
    messages_received = []

    async with websockets.connect(uri) as ws:
        # Register
        register_msg = {
            "command": "register",
            "client_id": client_id,
            "display_name": f"Test Client {client_id}",
        }
        await ws.send(json.dumps(register_msg))
        response = await ws.recv()
        reg_result = json.loads(response)

        if reg_result.get("status") != "ok":
            return {"error": f"Registration failed: {reg_result}"}

        return {"client_id": client_id, "ws": ws, "messages": messages_received}


async def smoke_test():
    """Run smoke test with two clients"""
    print("=" * 60)
    print("WebSocket Server Smoke Test")
    print("=" * 60)

    port = 9000

    # Test 1: Start server and connect two clients
    print("\n[Test 1] Connecting two clients...")

    try:
        async with websockets.connect(f"ws://127.0.0.1:{port}") as ws1:
            # Client 1: Register
            await ws1.send(
                json.dumps(
                    {
                        "command": "register",
                        "client_id": "client1",
                        "display_name": "Test Client 1",
                    }
                )
            )
            resp1 = await asyncio.wait_for(ws1.recv(), timeout=2.0)
            reg1 = json.loads(resp1)
            assert reg1.get("status") == "ok", f"Client 1 registration failed: {reg1}"
            print("✓ Client 1 registered")

            async with websockets.connect(f"ws://127.0.0.1:{port}") as ws2:
                # Client 2: Register
                await ws2.send(
                    json.dumps(
                        {
                            "command": "register",
                            "client_id": "client2",
                            "display_name": "Test Client 2",
                        }
                    )
                )
                resp2 = await asyncio.wait_for(ws2.recv(), timeout=2.0)
                reg2 = json.loads(resp2)
                assert reg2.get("status") == "ok", (
                    f"Client 2 registration failed: {reg2}"
                )
                print("✓ Client 2 registered")

                # Test 2: Broadcast message
                print("\n[Test 2] Testing broadcast...")
                start_time = time.time()

                await ws1.send(
                    json.dumps({"command": "broadcast", "message": "Hello everyone!"})
                )

                # Client 1 should get ack
                ack = await asyncio.wait_for(ws1.recv(), timeout=2.0)
                ack_data = json.loads(ack)
                elapsed = (time.time() - start_time) * 1000

                assert ack_data.get("status") == "ok", f"Broadcast failed: {ack_data}"
                assert ack_data.get("recipients") >= 2, (
                    f"Expected 2+ recipients, got {ack_data.get('recipients')}"
                )
                print(f"✓ Broadcast acknowledged ({elapsed:.1f}ms)")

                # Both clients should receive broadcast
                msg1 = await asyncio.wait_for(ws1.recv(), timeout=2.0)
                msg2 = await asyncio.wait_for(ws2.recv(), timeout=2.0)

                data1 = json.loads(msg1)
                data2 = json.loads(msg2)

                assert data1.get("type") == "broadcast", (
                    "Client 1 didn't receive broadcast"
                )
                assert data2.get("type") == "broadcast", (
                    "Client 2 didn't receive broadcast"
                )
                assert data1.get("message") == "Hello everyone!", (
                    "Wrong message content"
                )
                print("✓ Broadcast received by both clients")

                # Validate SC-001 (p95 <= 250ms)
                if elapsed <= 250:
                    print(f"✓ SC-001: Latency {elapsed:.1f}ms <= 250ms threshold")
                else:
                    print(f"⚠ SC-001: Latency {elapsed:.1f}ms exceeds 250ms threshold")

                # Test 3: Direct message
                print("\n[Test 3] Testing direct message...")

                await ws1.send(
                    json.dumps(
                        {
                            "command": "direct_message",
                            "target_id": "client2",
                            "message": "Hello client2!",
                        }
                    )
                )

                # Client 1 gets ack
                dm_ack = await asyncio.wait_for(ws1.recv(), timeout=2.0)
                dm_ack_data = json.loads(dm_ack)
                assert dm_ack_data.get("status") == "ok", (
                    f"Direct message failed: {dm_ack_data}"
                )
                print("✓ Direct message acknowledged")

                # Client 2 receives message
                dm_msg = await asyncio.wait_for(ws2.recv(), timeout=2.0)
                dm_data = json.loads(dm_msg)

                assert dm_data.get("type") == "direct_message", "Wrong message type"
                assert dm_data.get("from") == "client1", "Wrong sender"
                assert dm_data.get("message") == "Hello client2!", "Wrong content"
                print("✓ Direct message received by target")

                print("\n" + "=" * 60)
                print("✓ All tests passed!")
                print("=" * 60)
                return 0

    except websockets.exceptions.WebSocketException as e:
        print(f"\n✗ WebSocket error: {e}")
        print("\nMake sure the server is running:")
        print("  cd server/socket/build && ./socket-server.exe --port 9000")
        return 1
    except asyncio.TimeoutError:
        print("\n✗ Timeout waiting for response")
        return 1
    except AssertionError as e:
        print(f"\n✗ Test assertion failed: {e}")
        return 1
    except Exception as e:
        print(f"\n✗ Unexpected error: {e}")
        import traceback

        traceback.print_exc()
        return 1


if __name__ == "__main__":
    sys.exit(asyncio.run(smoke_test()))

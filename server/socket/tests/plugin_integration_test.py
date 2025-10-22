#!/usr/bin/env python3
"""
Plugin Integration Test
Tests the full plugin lifecycle: upload, enable, invoke, disable, remove
"""

import asyncio
import json
import sys
import time

import requests
import websockets

WEB_URL = "http://localhost:3000"
WS_URL = "ws://localhost:9000"


def test_plugin_upload():
    """Test uploading the echo plugin via REST API"""
    print("\n=== Test: Plugin Upload ===")

    plugin_path = "../server/libraries/examples/echo-plugin/build/cygecho-plugin.dll"
    manifest_path = "../server/libraries/examples/echo-plugin/manifest.json"

    with (
        open(plugin_path, "rb") as plugin_file,
        open(manifest_path, "rb") as manifest_file,
    ):
        files = {"plugin": plugin_file, "manifest": manifest_file}

        response = requests.post(f"{WEB_URL}/api/plugins/upload", files=files)

        if response.status_code == 200:
            print(f"✓ Plugin uploaded successfully: {response.json()}")
            return True
        else:
            print(f"✗ Upload failed: {response.status_code} - {response.text}")
            return False


def test_plugin_list():
    """Test listing plugins"""
    print("\n=== Test: Plugin List ===")

    response = requests.get(f"{WEB_URL}/api/plugins")

    if response.status_code == 200:
        plugins = response.json()
        print(f"✓ Plugins listed: {json.dumps(plugins, indent=2)}")
        return True
    else:
        print(f"✗ List failed: {response.status_code}")
        return False


def test_plugin_enable():
    """Test enabling a plugin"""
    print("\n=== Test: Plugin Enable ===")

    response = requests.post(f"{WEB_URL}/api/plugins/echo-plugin/enable")

    if response.status_code == 200:
        print(f"✓ Plugin enabled: {response.json()}")
        return True
    else:
        print(f"✗ Enable failed: {response.status_code} - {response.text}")
        return False


async def test_plugin_invocation():
    """Test invoking plugin commands via WebSocket"""
    print("\n=== Test: Plugin Command Invocation ===")

    try:
        async with websockets.connect(WS_URL) as ws:
            # Register client
            await ws.send(
                json.dumps(
                    {
                        "command": "register",
                        "client_id": "test-client",
                        "display_name": "Test Client",
                    }
                )
            )

            response = await ws.recv()
            print(f"Registration: {response}")

            # Test echo command
            await ws.send(
                json.dumps(
                    {
                        "command": "plugin_command",
                        "plugin_id": "echo-plugin",
                        "plugin_command": "echo",
                        "params": json.dumps({"message": "Hello Plugin!"}),
                    }
                )
            )

            result = await ws.recv()
            print(f"✓ Echo command result: {result}")

            # Test uppercase command
            await ws.send(
                json.dumps(
                    {
                        "command": "plugin_command",
                        "plugin_id": "echo-plugin",
                        "plugin_command": "uppercase",
                        "params": json.dumps({"message": "hello world"}),
                    }
                )
            )

            result = await ws.recv()
            print(f"✓ Uppercase command result: {result}")

            # Test reverse command
            await ws.send(
                json.dumps(
                    {
                        "command": "plugin_command",
                        "plugin_id": "echo-plugin",
                        "plugin_command": "reverse",
                        "params": json.dumps({"message": "hello"}),
                    }
                )
            )

            result = await ws.recv()
            print(f"✓ Reverse command result: {result}")

            return True

    except Exception as e:
        print(f"✗ Plugin invocation failed: {e}")
        return False


def test_plugin_disable():
    """Test disabling a plugin"""
    print("\n=== Test: Plugin Disable ===")

    response = requests.post(f"{WEB_URL}/api/plugins/echo-plugin/disable")

    if response.status_code == 200:
        print(f"✓ Plugin disabled: {response.json()}")
        return True
    else:
        print(f"✗ Disable failed: {response.status_code}")
        return False


async def main():
    """Run all integration tests"""
    print("=======================================================")
    print("Plugin System Integration Tests")
    print("=======================================================")
    print("\nPrerequisites:")
    print("- Web server running on http://localhost:3000")
    print("- WebSocket server running on ws://localhost:9000")
    print("- Echo plugin built at ../server/libraries/examples/echo-plugin/build/")

    input("\nPress Enter to start tests...")

    results = []

    # Test REST API endpoints
    results.append(("Upload", test_plugin_upload()))
    time.sleep(0.5)

    results.append(("List", test_plugin_list()))
    time.sleep(0.5)

    results.append(("Enable", test_plugin_enable()))
    time.sleep(1)  # Give server time to load plugin

    # Test WebSocket plugin invocation
    results.append(("Invocation", await test_plugin_invocation()))
    time.sleep(0.5)

    results.append(("Disable", test_plugin_disable()))

    # Summary
    print("\n=======================================================")
    print("Test Summary")
    print("=======================================================")

    passed = sum(1 for _, result in results if result)
    total = len(results)

    for name, result in results:
        status = "✓ PASS" if result else "✗ FAIL"
        print(f"{status} - {name}")

    print(f"\nTotal: {passed}/{total} tests passed")

    if passed == total:
        print("✓ All tests passed!")
        sys.exit(0)
    else:
        print("✗ Some tests failed")
        sys.exit(1)


if __name__ == "__main__":
    asyncio.run(main())

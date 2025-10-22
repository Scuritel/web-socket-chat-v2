# Integration Test Guide

## Overview
Comprehensive end-to-end testing of the WebSocket Plugin Server, validating the complete plugin lifecycle from upload through invocation.

## Prerequisites

### 1. Build Components
```bash
# Build C++ WebSocket server
cd server/socket/build
cmake .. -G "Unix Makefiles"
make

# Build echo plugin example
cd ../libraries/examples/echo-plugin
mkdir -p build && cd build
cmake .. -G "Unix Makefiles"
make

# Install web dependencies
cd ../../web
npm install
```

### 2. Python Dependencies
```bash
cd server/socket/tests
pip install requests websockets
```

## Running Tests

### Manual Test Execution

#### Step 1: Start C++ WebSocket Server
```bash
cd server/socket/build
./socket-server.exe --port 9000
```

Expected output:
```
WebSocket Plugin Server starting on port 9000
Server listening on port 9000
Plugin manager started (monitoring ../libraries)
```

#### Step 2: Start Web Management Server
In a new terminal:
```bash
cd server/web
npm start
```

Expected output:
```
Web server listening on port 3000
```

#### Step 3: Run Integration Tests
In a third terminal:
```bash
cd server/socket/tests
python plugin_integration_test.py
```

Expected output:
```
=======================================================
Plugin Integration Tests
=======================================================

Prerequisites:
- Web server running on http://localhost:3000
- WebSocket server running on ws://localhost:9000
- Echo plugin built at ../server/libraries/examples/echo-plugin/build/

Press Enter to start tests...

=== Test: Plugin Upload ===
✓ Plugin uploaded successfully: {...}

=== Test: Plugin List ===
✓ Plugins listed: [...]

=== Test: Plugin Enable ===
✓ Plugin enabled: {...}

=== Test: Plugin Command Invocation ===
Registration: {"status":"ok",...}
✓ Echo command result: {...}
✓ Uppercase command result: {...}
✓ Reverse command result: {...}

=== Test: Plugin Disable ===
✓ Plugin disabled: {...}

=======================================================
Test Summary
=======================================================
✓ PASS - Upload
✓ PASS - List
✓ PASS - Enable
✓ PASS - Invocation
✓ PASS - Disable

Total: 5/5 tests passed
✓ All tests passed!
```

### Automated Test Script

For CI/CD integration:

```bash
#!/bin/bash
# run-integration-tests.sh

set -e

echo "Starting servers..."

# Start C++ server in background
cd server/socket/build
./socket-server.exe --port 9000 &
CPP_PID=$!

# Start web server in background
cd ../../web
npm start &
WEB_PID=$!

# Wait for servers to start
sleep 5

# Run tests
cd ../socket/tests
python plugin_integration_test.py

# Cleanup
kill $CPP_PID $WEB_PID
echo "Tests complete!"
```

## Test Coverage

### T023: Plugin Integration Test
**Status**: Complete  
**Script**: `server/socket/tests/plugin_integration_test.py`

**Tests**:
1. **Upload** - POST `/api/plugins/upload` with .dll + manifest.json
2. **List** - GET `/api/plugins` returns uploaded plugin
3. **Enable** - POST `/api/plugins/echo-plugin/enable` creates `.enabled` flag
4. **Invocation** - WebSocket commands:
   - `echo` - Returns input as-is
   - `uppercase` - Converts to uppercase
   - `reverse` - Reverses string
5. **Disable** - POST `/api/plugins/echo-plugin/disable` removes `.enabled` flag

**Expected Results**:
- All REST API calls return 200 OK
- Plugin appears in listing with correct metadata
- Enable creates `.enabled` flag file
- C++ server loads plugin within 2 seconds (polling interval)
- WebSocket commands execute successfully
- Disable removes `.enabled` flag
- C++ server unloads plugin within 2 seconds

## Troubleshooting

### Servers Not Starting
- **Port already in use**: Change ports with `--port` flag or in `package.json`
- **Permission denied**: Run with appropriate permissions
- **Missing dependencies**: Verify build steps completed

### Plugin Upload Fails
- **404 Not Found**: Verify web server is running
- **Invalid manifest**: Check `manifest.json` against schema
- **File not found**: Verify plugin path is correct

### Plugin Not Loading
- **Check C++ server logs**: Should show "Loading plugin: echo-plugin"
- **Verify `.enabled` flag**: Should exist in `server/libraries/echo-plugin/.enabled`
- **Wait for polling**: Plugin manager checks every 2 seconds
- **Check plugin path**: Must be named `libecho-plugin.so` or `cygecho-plugin.dll`

### WebSocket Connection Fails
- **ECONNREFUSED**: C++ server not running
- **Handshake failed**: Check WebSocket protocol implementation
- **Timeout**: Increase connection timeout

### Commands Not Working
- **Plugin not loaded**: Check server logs
- **Command not found**: Verify command name matches manifest
- **Invalid params**: Check JSON formatting

## CI Integration

Add to `.github/workflows/ci.yml`:

```yaml
integration-test:
  runs-on: ubuntu-latest
  steps:
    - uses: actions/checkout@v3
    
    - name: Install dependencies
      run: |
        sudo apt-get install cmake g++ python3-pip
        pip3 install requests websockets
    
    - name: Build C++ server
      run: |
        cd server/socket
        mkdir -p build && cd build
        cmake .. -G "Unix Makefiles"
        make
    
    - name: Build echo plugin
      run: |
        cd server/libraries/examples/echo-plugin
        mkdir -p build && cd build
        cmake .. -G "Unix Makefiles"
        make
    
    - name: Install web dependencies
      run: |
        cd server/web
        npm install
    
    - name: Run integration tests
      run: |
        cd server/socket/build
        ./socket-server --port 9000 &
        cd ../../web
        npm start &
        sleep 5
        cd ../socket/tests
        python3 plugin_integration_test.py
```

## Next Steps

After integration tests pass:
1. **T024-T027**: Implement management UI
2. **T028**: Add logging and audit trail
3. **T029**: Enforce kill-switch in C++ plugin execution
4. **T030**: Write operator documentation

## References

- **Plugin Development**: `server/libraries/PLUGIN_DEVELOPMENT.md`
- **API Documentation**: `specs/001-websocket-plugin-server/contracts/openapi.yaml`
- **Phase 4 Status**: `specs/001-websocket-plugin-server/PHASE4_STATUS.md`

# Python WebSocket Clients

Two client applica#### Plugin Commands

```
/plugin <plugin_id> <command> [params]
```

Examples:
- `/plugin echo-plugin echo message="test"`
- `/p math-plugin add a=5 b=3`

**Direct Plugin Command Invocation with Positional Parameters (New!):**

You can invoke plugin commands directly without specifying the plugin ID, using natural positional arguments:

```
/<command_name> [arg1] [arg2] ...
```

**How It Works:**

The client automatically maps positional arguments to the plugin's parameters based on the parameter schema fetched from the management API.

**Single Parameter Commands:**
If a command has only ONE parameter, everything after the command is treated as that parameter's value:

```bash
/echo hello world              # message="hello world"
/echo this is a long message   # message="this is a long message"
```

**Multiple Parameter Commands:**
If a command has MULTIPLE parameters, arguments are separated by spaces. Use quotes for values with spaces:

```bash
/greet John 30                 # name="John", age="30"
/greet "John Doe" 30           # name="John Doe", age="30"
/calculate add 10 20           # operation="add", x="10", y="20"
```

**Examples:**

**Echo Plugin (single param):**
```bash
/echo hello world              # Entire text is the message
/echo The quick brown fox      # All words are the message
```

**Greet Plugin (multiple params):**
```bash
/greet Alice 25                # name="Alice", age="25"
/greet "John Doe" 30           # name="John Doe", age="30"
```

**Math Plugin (multiple params):**
```bash
/add 5 3                       # a="5", b="3"
/multiply 10 20                # x="10", y="20"
```

**Profile Plugin (multiple params):**
```bash
/profile alice alice@example.com 30
# username="alice", email="alice@example.com", age="30"

/profile "John Doe" john@example.com 30
# username="John Doe", email="john@example.com", age="30"
```

**Alternative Formats Still Supported:**

1. **JSON Format:**
   ```bash
   /echo {"message":"test"}
   /greet {"name":"John","age":"30"}
   ```

2. **Key=Value Format:**
   ```bash
   /echo message="test"
   /greet name="John" age=30
   ```

The client auto-detects the format:
- Tries JSON parsing first
- If JSON fails and parameter schema exists → positional parsing
- Otherwise → key=value parsing

The client automatically fetches available plugin commands from the management API and maps them for quick access. Type `/help` to see all available plugin commands. interacting with the WebSocket Plugin Server.

## 🎮 Interactive Client (Recommended)

A REPL-based interactive client for real-time communication.

### Quick Start

```bash
# Install dependencies
pip install -r requirements.txt

# Connect to default server (localhost:9000)
python interactive_client.py

# Connect to custom server
python interactive_client.py --host example.com --port 8080
```

### Usage

Once connected, you'll see a prompt like `[client-abc123]>`. Type commands starting with `/`:

#### Registration (Required First Step)

```
/register [display_name]
```

Examples:
- `/register` - Register with auto-generated ID
- `/register Alice` - Register as "Alice"

#### Messaging Commands

```
/broadcast <message>        # Send to all clients
/dm <target_id> <message>   # Send private message
```

Examples:
- `/broadcast Hello everyone!`
- `/dm client-xyz789 Private message here`

#### Plugin Commands

```
/plugin <plugin_id> <command> [params_json]
```

Examples:
- `/plugin echo-plugin echo {"message":"test"}`
- `/plugin math-plugin add {"a":5,"b":3}`

#### Utility Commands

```
```
/help       # Show all commands
/status     # Show connection info
/quit       # Disconnect and exit
```

**Note:** When you connect, the client automatically fetches all available plugin commands from the management API (http://localhost:3000/api/commands) and allows you to invoke them directly using `/<command_name>` syntax.

### Example Session
```

### Command Shortcuts

- `/bc` = `/broadcast`
- `/p` = `/plugin`
- `/dm` = `/direct`
- `/?` = `/help`

### Example Session

```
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

[client-abc123]> /echo hello world
✅ Plugin response:
{
  "status": "ok",
  "result": "ECHO: hello world"
}

[client-abc123]> /greet "John Doe" 30
✅ Plugin response:
{
  "status": "ok",
  "result": "Hello, John Doe! You are 30 years old."
}

[client-abc123]> /add 5 3
✅ Plugin response:
{
  "status": "ok",
  "result": "8"
}

[client-abc123]> /status

📊 Status:
  Connected: ✅ Yes
  Registered: ✅ Yes
  Client ID: client-abc123
  Server: ws://localhost:9000

[client-abc123]> /quit
👋 Goodbye!
✅ Connection closed
```

### Receiving Messages

While you're connected, you'll automatically receive:
- **Broadcasts**: `📢 Broadcast from <sender>: <message>`
- **Direct Messages**: `💬 Direct message from <sender>: <message>`

Messages appear even while you're typing, and your prompt is restored.

---

## 🔧 CLI Client (Non-Interactive)

Command-line client for scripting and automation.

### Quick Start

```bash
python cli.py --command <command> [options]
```

### Available Commands

#### Register

```bash
python cli.py --command register \
  --client-id my-client \
  --display-name "My Client"
```

#### Broadcast

```bash
python cli.py --command broadcast \
  --client-id my-client \
  --message "Hello everyone"
```

#### Direct Message

```bash
python cli.py --command direct_message \
  --client-id my-client \
  --target-id other-client \
  --message "Private message"
```

#### Plugin Command

```bash
python cli.py --command plugin_command \
  --client-id my-client \
  --plugin-id echo-plugin \
  --plugin-command echo \
  --params '{"message":"test"}'
```

#### Help Command

```bash
python cli.py --command help --client-id my-client
```

### Connection Options

```bash
--host <hostname>    # Default: localhost
--port <port>        # Default: 9000
```

Example:
```bash
python cli.py --host example.com --port 8080 --command register --client-id test
```

### Scripting Example

```bash
#!/bin/bash
CLIENT_ID="automation-bot"

# Register
python cli.py --command register --client-id $CLIENT_ID

# Send broadcast
python cli.py --command broadcast --client-id $CLIENT_ID --message "Bot online"

# Execute plugin command
python cli.py --command plugin_command \
  --client-id $CLIENT_ID \
  --plugin-id data-processor \
  --plugin-command process \
  --params '{"file":"data.csv"}'

# Send status update
python cli.py --command broadcast --client-id $CLIENT_ID --message "Processing complete"
```

---

## 🔍 Comparison

| Feature | Interactive Client | CLI Client |
|---------|-------------------|------------|
| **Use Case** | Manual testing, exploration | Scripting, automation |
| **Interface** | REPL with prompt | Single command execution |
| **Receiving Messages** | Yes, real-time | No |
| **Session Persistence** | Yes, stays connected | No, connects per command |
| **User Experience** | Friendly, guided | Direct, minimal output |
| **Best For** | Development, debugging | CI/CD, batch operations |

---

## 🛠️ Requirements

Create a `requirements.txt` file:

```txt
websockets>=12.0
```

Install with:
```bash
pip install -r requirements.txt
```

Or install directly:
```bash
pip install websockets
```

---

## 🐛 Troubleshooting

### Connection Refused

**Problem:** `Connection failed: [Errno 111] Connection refused`

**Solution:** Make sure the WebSocket server is running:
```bash
cd ../../server/socket/build
./socket-server --port 9000
```

### Module Not Found: websockets

**Problem:** `ModuleNotFoundError: No module named 'websockets'`

**Solution:**
```bash
pip install websockets
```

### Registration Failed

**Problem:** `❌ Registration failed: Invalid client ID`

**Solution:** Use alphanumeric characters and hyphens only:
- ✅ Good: `client-123`, `alice-bot`
- ❌ Bad: `client@123`, `alice bot`

### Plugin Command Fails

**Problem:** `❌ Plugin command failed: Plugin not found`

**Solutions:**
1. Check if plugin is enabled in management UI (http://localhost:3000/pages/plugins/)
2. Verify plugin ID matches exactly (case-sensitive)
3. Check plugin loaded: Look for log entry in `server/socket/build/logs/socket_audit.log`

### JSON Parse Error

**Problem:** `❌ Invalid JSON parameters`

**Solution:** Ensure parameters are valid JSON:
```bash
# Wrong
/plugin echo-plugin echo {message:test}

# Correct
/plugin echo-plugin echo {"message":"test"}
```

---

## 📚 Advanced Usage

### Multiple Clients

Run multiple interactive clients simultaneously in different terminals:

**Terminal 1:**
```bash
python interactive_client.py
/register Alice
```

**Terminal 2:**
```bash
python interactive_client.py
/register Bob
```

Now Alice and Bob can exchange messages!

### Background Listener

Keep a client connected to monitor all broadcasts:

```bash
python interactive_client.py &
# In the client:
/register Monitor
# Keep this running, it will show all broadcast messages
```

### Automation Script

Combine CLI client with shell scripting:

```bash
#!/bin/bash
# health_check.sh

RESULT=$(python cli.py --command plugin_command \
  --client-id health-checker \
  --plugin-id monitor-plugin \
  --plugin-command status \
  --params '{}')

if echo "$RESULT" | grep -q "\"status\":\"ok\""; then
  echo "✅ System healthy"
  exit 0
else
  echo "❌ System unhealthy"
  exit 1
fi
```

---

## 🔗 Related Documentation

- **Server Setup**: [../../README.md](../../README.md)
- **API Reference**: [../../specs/001-websocket-plugin-server/contracts/openapi.yaml](../../specs/001-websocket-plugin-server/contracts/openapi.yaml)
- **Plugin Development**: [../../server/libraries/examples/echo-plugin/README.md](../../server/libraries/examples/echo-plugin/README.md)
- **Operator Guide**: [../../specs/001-websocket-plugin-server/OPERATOR_GUIDE.md](../../specs/001-websocket-plugin-server/OPERATOR_GUIDE.md)

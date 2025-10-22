# Feature Specification: WebSocket plugin server + client

**Feature Branch**: `001-websocket-plugin-server`  
**Created**: 2025-10-22  
**Status**: Draft  
**Input**: User description: "Create websocket server and client apps; server loads .so plugins dynamically; web UI to manage plugins; client supports registration, broadcast, direct message"

## Clarifications

### Session 2025-10-22

- Q1: Plugin manifest & command ABI format → A JSON manifest with a versioned schema and typed command signatures (Option B). Server will validate manifest schema at upload time and reject incompatible or malformed manifests.
- Q2: Plugin command invocation permissions → Option A: No permissions required; any connected client may invoke plugin commands.
 - Q3: Plugin trust / verification model → Option D: Open uploads (no trust checks). Server accepts uploads without operator approval or signature verification.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Basic messaging & client registration (Priority: P1)

As a chat user I want to register a client with the server, broadcast messages to all connected clients, and send direct messages to a specific connected client so I can communicate in real-time.

**Why this priority**: Core functionality — without registration and messaging the system provides no value.

**Independent Test**: Start server and one or more clients. Verify registration acknowledgement, broadcast reaches all clients, direct message is delivered to specified recipient only.

**Acceptance Scenarios**:

1. **Given** a running server and two clients A and B, **When** A registers and sends a broadcast message, **Then** B receives the message and A receives server ack.
2. **Given** a running server and two clients A and B, **When** A sends a direct message to B, **Then** only B receives the message and A receives delivery confirmation.

---

### User Story 2 - Dynamic plugin loading via .so (Priority: P2)

As an operator I want to upload a shared library (.so) via the web UI, enable it, and have the server immediately support new commands provided by that library without restarting the server.

**Why this priority**: Extensibility is a core differentiator for the product; plugins must be manageable at runtime.

**Independent Test**: Upload a simple .so plugin that adds a test command (e.g., `echo-plugin`), enable it in the UI, then invoke the new command from a connected client and verify the server routes it to the plugin and returns expected output.

**Acceptance Scenarios**:

1. **Given** server is running and plugin file uploaded but disabled, **When** operator enables plugin from UI, **Then** server registers plugin commands and they are available to clients.
2. **Given** plugin enabled, **When** operator disables plugin from UI, **Then** server stops exposing plugin commands and existing clients receive a notification that the commands are unavailable.

---

### User Story 3 - Plugin management UI (Priority: P3)

As an operator I want a web page listing uploaded plugins, their status (enabled/disabled), and controls to enable/disable and remove plugins so I can manage server behaviour.

**Why this priority**: Operational convenience — required for safe plugin lifecycle management.

**Independent Test**: Upload multiple plugin .so files, use the UI to enable/disable each, ensure server reflects changes and clients observe availability changes.

**Acceptance Scenarios**:

1. **Given** multiple uploaded plugins, **When** operator views plugin page, **Then** each plugin is listed with metadata (name, version, uploaded date, status).
2. **Given** operator disables a plugin, **When** a client attempts to use a command from that plugin, **Then** server responds with standardized error indicating command unavailable.

---

### Edge Cases

- What happens when a plugin fails to load due to ABI mismatch or missing symbols? Server MUST reject the plugin and report a clear error in the UI and logs.
- How does the system handle malicious or crashing plugins? Plugins MUST be validated and loaded with isolation where possible; on plugin crash, server SHOULD unload plugin and notify operator.

- What happens when an uploaded plugin is malicious or crafted to exploit the server? With open uploads allowed (no trust checks), the server is at elevated risk. The server MUST:
	- Strictly validate plugin file type and manifest schema before loading.
	- Enforce runtime guards: input validation, timeouts, error handling, and rate limiting for plugin-invoked commands.
	- Allow immediate disable/unload via the management UI and log all uploads with uploader metadata (uploader IP, timestamp) for audit.
	- Provide an emergency kill-switch to disable plugin execution globally.

**Security note**: Choosing open uploads (no trust checks) combined with in-process plugin loading significantly increases the attack surface. This configuration is suitable only for controlled, non-production environments, experiments, or demos. For production, require signed plugins or operator approval and stronger isolation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST accept WebSocket connections on a configurable IP and port and maintain a registry of connected clients.
- **FR-002**: Clients MUST be able to register with a unique client identifier and receive a registration acknowledgement.
- **FR-003**: Clients MUST be able to send a `broadcast` command that the server relays to all other connected and registered clients.
- **FR-004**: Clients MUST be able to send a `direct_message` command indicating recipient client id; server MUST deliver to that client only.
- **FR-005**: The web-server MUST provide an upload endpoint for shared libraries (.so files) and a management UI listing uploaded plugins.
- **FR-006**: Uploaded plugins MUST declare a machine-readable, versioned JSON manifest describing new commands. The manifest schema MUST include at minimum:
	- `manifest_version` (string) — semantic version for the manifest schema
	- `plugin_name` (string), `plugin_version` (string)
	- `commands` (array) where each command includes:
		- `name` (string)
		- `description` (string)
		- `input_schema` (JSON Schema fragment or concise typed descriptor)
		- `output_schema` (JSON Schema fragment or concise typed descriptor)
		- `required_permission` (string, optional) — permission level required to invoke the command

	The server MUST validate the manifest against the declared `manifest_version` and verify typed command signatures before attempting to load the plugin.
- **FR-007**: Server MUST be able to load/unload plugin shared libraries at runtime without restarting. Enabling a plugin MUST register its commands; disabling MUST unregister them.
- **FR-008**: When a plugin is enabled, its commands MUST be immediately available for invocation by connected clients.
- **FR-009**: The management UI MUST allow operators to enable, disable, and remove uploaded plugins; the server MUST synchronize state with the UI actions.
- **FR-010**: Server MUST log plugin lifecycle events (upload, enable, disable, load failure) and client command invocations.
- **FR-011**: The server MUST validate uploaded plugin files to avoid obvious mismatches (e.g., wrong file type). Target OS/ABI: Linux x86_64 (ELF `.so`) — uploads for other ABIs SHOULD be rejected with a clear error unless the operator provides explicit cross-platform support.
- **FR-012**: The server MUST implement a simple authentication gate for the management UI to prevent unauthorized uploads. MVP auth: basic username/password (HTTP Basic auth over TLS recommended for deployments).
- **FR-013**: The server WILL load plugins in-process using the OS loader (e.g., `dlopen`) and invoke declared entry points via guarded calls. This approach is chosen per operator preference for minimal isolation. The server MUST catch plugin errors, refuse to register a plugin that fails initialization, and log failures. For higher safety, the implementation SHOULD offer an optional helper-process mode for plugins in later iterations.

**FR-014**: By operator choice, plugin commands are invocable by any connected and registered client without additional permission checks. The server MUST still validate command inputs against the plugin's declared `input_schema` and enforce rate limiting if misuse is detected.

### Key Entities *(include if feature involves data)*

- **Client**: connected WebSocket user; attributes: client_id (string), connection_id, metadata (display name, connected_at)
- **Plugin**: uploaded shared library; attributes: plugin_id, name, version, uploaded_at, status (enabled/disabled), declared_commands (list)
- **Command**: name, description, input_schema, output_schema, plugin_id (nullable)

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A registered client can broadcast a message and 95% of connected clients receive it within 250ms under a small-scale test (<= 50 concurrent clients).
- **SC-002**: Loading a correct plugin and enabling it through the web UI results in its commands being invocable within 5 seconds of enable action.
- **SC-003**: The plugin management UI shows accurate status for plugins within 2 seconds of any change.
- **SC-004**: Invalid plugin uploads (wrong file type or ABI mismatch) are rejected with a clear error and do not crash the server.


**Assumptions**:

- Target deployment OS is Linux x86_64 and `.so` refers to ELF shared objects; server will accept only Linux x86_64 plugin files for MVP.
- MVP UI authentication is basic username/password (HTTP Basic) configured via environment or config; operator should enable TLS in deployment.
- Plugins provide a JSON manifest describing commands; the server and plugin must agree on a stable ABI for manifest parsing and command registration.

- Operational note: Because uploads are accepted without signature or operator approval, deployments MUST run the server in isolated environments (network restrictions, containers, or VMs) and operators SHOULD enable monitoring and automated alerts for anomalous plugin behaviors.

**Notes on isolation**: Per operator choice, plugins are loaded in-process (no separate sandbox) to allow minimal overhead and instant command availability. This increases risk — implementation MUST include strong validation and guarded invocation (catch panics/exceptions). Consider transitioning to helper-process isolation if plugin stability or security becomes a concern.

**Out of scope**:

- Building cross-platform plugin toolchains, packaging plugins for macOS/different ABIs.
- Deep security sandboxing of plugins beyond process isolation for MVP.

*** End Patch

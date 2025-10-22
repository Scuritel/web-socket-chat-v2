# Feature Specification: WebSocket plugin server + client

**Feature Branch**: `001-websocket-plugin-server`  
**Created**: 2025-10-22  
**Status**: Draft  
**Input**: User description: "Create websocket server and client apps; server loads .so plugins dynamically; web UI to manage plugins; client supports registration, broadcast, direct message"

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

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST accept WebSocket connections on a configurable IP and port and maintain a registry of connected clients.
- **FR-002**: Clients MUST be able to register with a unique client identifier and receive a registration acknowledgement.
- **FR-003**: Clients MUST be able to send a `broadcast` command that the server relays to all other connected and registered clients.
- **FR-004**: Clients MUST be able to send a `direct_message` command indicating recipient client id; server MUST deliver to that client only.
- **FR-005**: The web-server MUST provide an upload endpoint for shared libraries (.so files) and a management UI listing uploaded plugins.
- **FR-006**: Uploaded plugins MUST declare a machine-readable manifest (e.g., JSON) describing new commands, their names, input format, and output format.
- **FR-007**: Server MUST be able to load/unload plugin shared libraries at runtime without restarting. Enabling a plugin MUST register its commands; disabling MUST unregister them.
- **FR-008**: When a plugin is enabled, its commands MUST be immediately available for invocation by connected clients.
- **FR-009**: The management UI MUST allow operators to enable, disable, and remove uploaded plugins; the server MUST synchronize state with the UI actions.
- **FR-010**: Server MUST log plugin lifecycle events (upload, enable, disable, load failure) and client command invocations.
- **FR-011**: The server MUST validate uploaded plugin files to avoid obvious mismatches (e.g., wrong file type). [NEEDS CLARIFICATION: Target OS/ABI for .so files — Linux x86_64 assumed unless otherwise specified]
- **FR-012**: The server MUST implement a simple authentication gate for the management UI (e.g., basic auth) to prevent unauthorized uploads. [NEEDS CLARIFICATION: Preferred auth method for UI — allow operator to confirm]
- **FR-013**: The server SHOULD provide a safe execution environment for plugins (e.g., run in separate process or guarded call) to reduce impact of plugin failures. [NEEDS CLARIFICATION: Level of sandboxing/isolation required]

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

- Default target deployment OS is Linux x86_64 and `.so` refers to ELF shared objects unless the operator specifies otherwise.
- Minimal UI authentication (basic auth) is acceptable for initial MVP; production deployments should integrate with stronger auth mechanisms (SSO/OAuth).
- Plugins are expected to provide a small JSON manifest describing commands; the server and plugin must agree on a stable ABI for command registration.

**Out of scope**:

- Building cross-platform plugin toolchains, packaging plugins for macOS/different ABIs.
- Deep security sandboxing of plugins beyond process isolation for MVP.

*** End Patch

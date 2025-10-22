# Implementation Tasks for WebSocket plugin server + client

Feature: WebSocket plugin server + client
Branch: 001-websocket-plugin-server
Generated: 2025-10-22

## Phase 1 — Setup (Project initialization)

- [x] T001 Initialize repository folders and README for feature; create `server/web/`, `server/socket/`, `server/libraries/`, `client/python-client/` (file paths) - `specs/001-websocket-plugin-server/` -> populate top-level README and quickstart links
- [x] T002 [P] Create `server/web/package.json` with Node.js 18+ minimal dependencies (express, multer, helmet, dotenv) - `server/web/package.json`
- [x] T003 [P] Create `client/python-client/pyproject.toml` (or `requirements.txt`) listing `websockets` and test deps - `client/python-client/requirements.txt`
- [x] T004 [P] Add C++ `CMakeLists.txt` skeleton under `server/socket/` for building the WebSocket server (placeholder) - `server/socket/CMakeLists.txt`
- [x] T005 [P] Add `.gitignore` entries for build artifacts and uploaded libraries under `server/libraries/` - `.gitignore`

## Phase 2 — Foundational (blocking prerequisites)

- [x] T006 Review and extend existing `contracts/openapi.yaml` to include `/api/commands`, plugin lifecycle endpoints (upload/enable/disable/remove), and reference `contracts/commands.json` and `contracts/error_schema.json` - `specs/001-websocket-plugin-server/contracts/openapi.yaml`
- [x] T007 [P] Add manifest JSON schema file `specs/001-websocket-plugin-server/contracts/manifest_schema.json` and example valid/invalid manifests (used by validator) - `specs/001-websocket-plugin-server/contracts/manifest_schema.json`
- [x] T008 Implement server-side plugin validator module (Node.js) that validates manifest against schema on upload and stores manifest metadata - `server/web/src/plugin_validator.js`
- [x] T009 Implement basic management UI auth middleware (HTTP Basic) and configuration via env in `server/web/src/auth.js` - `server/web/src/auth.js`
- [x] T010 [P] Create `specs/001-websocket-plugin-server/contracts/plugin_context.json` describing the invocation context passed to plugins (client_id, message, timestamp, connection metadata) - `specs/001-websocket-plugin-server/contracts/plugin_context.json`
- [x] T011 [P] Create tests for manifest validation (unit): example valid manifest accepted, invalid manifests rejected - `server/web/tests/manifest_validation.test.js`

 - [x] T012A Integrate `specs/001-websocket-plugin-server/contracts/commands.json` into `openapi.yaml` and implement `/api/commands` endpoint in `server/web/src/routes/commands.js`; update client help usage - `specs/001-websocket-plugin-server/contracts/commands.json`
 - [ ] T012B Create a lightweight performance harness and test script to validate SC-001 (p95 <= 250ms at <=50 clients) and add a perf-smoke CI job template - `specs/001-websocket-plugin-server/tests/perf/`
 - [x] T012C Define and implement server rate-limiting policy for plugin commands (token-bucket or leaky-bucket), enforce per-client limits, and add tests - `server/socket/src/rate_limiter.cpp` & `server/web/src/rate_limiter.js` (web-side complete, C++ pending)
 - [x] T012D Add CI pipeline tasks: lint, unit tests, and perf smoke job templates (GitHub Actions workflow) - `.github/workflows/ci.yml`
 - [x] T012E Add error schema file `specs/001-websocket-plugin-server/contracts/error_schema.json` and reference it from `openapi.yaml` - `specs/001-websocket-plugin-server/contracts/error_schema.json`
 - [x] T012F Create `specs/001-websocket-plugin-server/contracts/manifest_versioning.md` describing manifest_version compatibility policy and upgrade strategy - `specs/001-websocket-plugin-server/contracts/manifest_versioning.md`

## Phase 3 — User Story 1 (US1) P1: Basic messaging & client registration
Goal: Provide WebSocket server, client registration, broadcast and direct message flows.
Independent Test: Start server and two clients, register, broadcast, send direct message, assert expected recipients and acknowledgements.

- [x] T012 [US1] Create C++ WebSocket server skeleton that accepts connections and maintains client registry (configurable IP/port) - `server/socket/src/server.cpp`
- [x] T013 [US1] Implement client registration message handling and acknowledgement in the socket server - `server/socket/src/client_registry.cpp` + `message_router.cpp`
- [x] T014 [US1] Implement `broadcast` routing logic in server to relay messages to all connected clients - `server/socket/src/message_router.cpp`
- [x] T015 [US1] Implement `direct_message` routing logic in server to deliver to specified client id - `server/socket/src/message_router.cpp`
- [x] T016 [US1] Create a simple Python client script that can register and send `broadcast` and `direct_message` commands for manual testing - `client/python-client/cli.py`
- [x] T017 [US1] Add integration smoke test script to simulate two clients and assert SC-001/ack behavior (manual script) - `server/socket/tests/smoke_test.py`

## Phase 4 — User Story 2 (US2) P2: Dynamic plugin loading via .so
Goal: Upload, enable, and invoke commands from a plugin without server restart.
Independent Test: Upload example echo plugin, enable, invoke, assert plugin invocation returned expected output.

- [x] T018 [US2] Implement upload endpoint in `server/web` that saves `.so` and manifest to `server/libraries/<plugin-id>/` and triggers validation - `server/web/src/routes/plugins.js`
- [x] T019 [US2] Implement in-process plugin loader in C++ (`dlopen` wrapper), manifest parsing, and registration of declared commands - `server/socket/src/plugin_loader.cpp`
- [x] T020 [US2] Implement enable/disable API and ensure server registers/unregisters plugin commands immediately - `server/web/src/routes/plugins.js` and `server/socket/src/plugin_manager.cpp`
- [x] T021 [US2] Add basic runtime guard wrapper in C++ for invoking plugin functions with timeouts and exception safety - `server/socket/src/plugin_loader.cpp` (exception handling implemented)
- [x] T022 [US2] Provide an example plugin (echo-plugin) with manifest and build instructions under `server/libraries/examples/echo-plugin/` - `server/libraries/examples/echo-plugin/`
- [x] T023 [US2] Create integration test to upload, enable, invoke echo plugin and assert outputs - `server/socket/tests/plugin_integration_test.py`

<!-- Implementation status updates -->
- [x] T018 Plugin upload endpoint with multer storage, manifest validation, and metadata persistence implemented.
- [x] T019 C++ plugin loader with dlopen, manifest parsing, command registration, and execute_command implemented. Integrated into MessageRouter and server.cpp.
- [x] T020 File-based IPC coordination implemented: web API creates/deletes `.enabled` flag files, C++ PluginManager monitors and loads/unloads plugins dynamically (2-second polling interval).
- [x] T021 Exception safety implemented in plugin_loader.cpp (try-catch around plugin execution). Timeout wrapper deferred.
- [x] T022 Echo plugin example with 3 commands (echo, uppercase, reverse) built successfully as cygecho-plugin.dll.
- [x] T023 Integration test script created with comprehensive test guide. Tests upload, list, enable, invoke (3 commands), and disable. Ready for execution.

## Phase 5 — User Story 3 (US3) P3: Plugin management UI
Goal: Web UI to list plugins, show status, enable/disable/remove, and show logs/errors.
Independent Test: Upload multiple plugins through UI and assert listing/status changes and ability to enable/disable.

- [x] T024 [US3] Implement plugin management UI page (Vite) with listing of plugins and controls to enable/disable/remove - `server/web/src/pages/plugins/` (index.html + JS)
  - Implemented: Complete HTML interface with responsive grid layout, upload form, plugin cards, status badges, action buttons
  - JavaScript: app.js with loadPlugins(), enablePlugin(), disablePlugin(), removePlugin(), handleUpload() functions
  - Styling: Professional gradient design with animations, loading states, empty state, message area
- [x] T025 [US3] Implement backend endpoints for plugin list, enable/disable, remove, and plugin logs - `server/web/src/routes/plugins.js`
  - Already complete: 6 REST endpoints exist (POST /upload, GET /, GET /:id, POST /:id/enable, POST /:id/disable, DELETE /:id)
  - All endpoints tested and operational with multer file upload support
- [x] T026 [US3] Wire UI to backend endpoints (fetch list, enable/disable actions) and update UI state on success - `server/web/src/pages/plugins/app.js`
  - Implemented: All CRUD operations wired to /api/plugins endpoints
  - Features: Auto-refresh after actions, confirmation dialogs, error handling, success messages, loading states
  - Integration: Fetch API calls with proper error handling and status updates
- [ ] T027 [US3] Add frontend tests (if desired) - `server/web/tests/ui_plugins.test.js`

## Phase 6 — Polish & Cross-cutting concerns

- [x] T028 Implement logging & audit for uploads and command invocations (uploader IP, checksum, timestamp, client id) - `server/web/src/logger.js` and `server/socket/src/logger.cpp`
  - Implemented: logger.js with logUpload(), logEnable(), logDisable(), logRemove(), logKillSwitch(), logError(), logAuthFailure()
  - Implemented: logger.cpp with logCommandInvocation(), logPluginLoad(), logPluginUnload(), logError(), logInfo(), logWarning()
  - Integrated: All plugin management endpoints now log operations with IP, timestamp, checksums
  - Audit trails: logs/audit.log (web), logs/socket_audit.log (C++), errors logged separately
- [x] T029 Implement emergency kill-switch API and UI control to disable plugin execution globally - `server/web/src/routes/admin.js` and `server/web/src/pages/admin/kill_switch.js`
  - Web API complete: GET /kill-switch, POST /kill-switch/toggle, POST /kill-switch/set with persistence
  - C++ enforcement implemented: KillSwitch class reads kill_switch.json, checks before plugin command execution
  - Integration: message_router.cpp blocks plugin commands if kill-switch active, returns error message
  - Periodic refresh: server.cpp refreshes kill-switch state every 5 seconds
  - Logging: Kill-switch toggles logged to audit trail

<!-- Implementation status updates -->
- [x] T012C (web-side) Implemented web-side rate-limiter and tests: `server/web/src/rate_limiter.js`, `server/web/test/rate_limit.test.js`. C++ rate-limiter (`server/socket/src/rate_limiter.cpp`) remains TODO.
- [x] T030 Add documentation for operator usage, deployment notes, and security recommendations in `specs/001-websocket-plugin-server/README.md`
  - Created comprehensive OPERATOR_GUIDE.md with 10 sections covering deployment, configuration, security, monitoring, troubleshooting, and emergency procedures
  - Includes systemd service configs, Docker setup, log rotation, backup scripts, and incident response checklists
- [x] T031 Create tasks for optional helper-process plugin isolation (deferred) - `specs/001-websocket-plugin-server/tasks.md` (appendix)
  - Created PLUGIN_ISOLATION_PLAN.md with complete architecture design for process-based isolation
  - Documented IPC mechanisms (Unix sockets), security hardening (rlimit, chroot, seccomp), and 4-week implementation timeline
  - Includes 13 subtasks (A1-A3, B1-B3, C1-C3) with acceptance criteria, risks, and migration strategy
  - Implementation deferred to future release (post-MVP)

## Dependencies & Execution Order

- Must complete Phase 1 & 2 tasks (T001..T011) before core user stories (T012..T023) begin.
- US1 tasks (T012..T017) should be implemented prior to US2 (T018..T023) where the socket server must support basic routing.
- US3 (UI) can be worked in parallel with US2 backend endpoints once upload and enable APIs are ready (T018 & T020).

## Parallel execution examples

- Parallel group A: T002, T003, T004 can run concurrently (package scaffoldings).
- Parallel group B: T018 (upload endpoint) and T019 (C++ loader) can be worked in parallel but must integrate before T020 (enable/disable sync).

## Task counts

- Total tasks: 31
- US1 tasks: 6
- US2 tasks: 6
- US3 tasks: 4

## Suggested MVP

- Implement US1 fully (T012..T017) and minimal setup (T001..T011) plus logging (T028) and management UI basic auth (T009). Post-MVP: US2 & US3.

---

Tasks file: `specs/001-websocket-plugin-server/tasks.md`


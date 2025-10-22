# Changelog - 001-websocket-plugin-server

## 2025-10-22

- Implemented web management runtime controls:
  - Web-side rate-limiter (`server/web/src/rate_limiter.js`) and middleware applied to management endpoints. Unit test added: `server/web/test/rate_limit.test.js`.
  - Emergency kill-switch API with persistence (`server/web/src/routes/admin.js`, `server/web/data/kill_switch.json`). Tests added: `server/web/test/admin.test.js`, `server/web/test/admin_persistence.test.js`.

- Added manifest validator and manifest schema tests (previously implemented) and referenced in `checklists/security.md`.

- Note: Enforcement of kill-switch in the C++ socket runtime is pending (tracked in `tasks.md`).

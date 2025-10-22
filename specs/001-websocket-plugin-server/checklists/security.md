# Security & API Requirements Checklist (Unit Tests for Requirements)

Purpose: Validate the quality, completeness, and clarity of security- and API-related requirements for the WebSocket plugin server feature.
Created: 2025-10-22
Audience: Release gate (QA / Security) — strict review depth
Depth: Strict (measurable acceptance criteria and traceability expected)

Notes:
- Based on clarifications: plugin uploads are experimental/advisory for full trust checks (Q1: B), plugin commands are invocable by everyone (Q2(a): everyone), input validation is required (Q2(b): yes), rate-limiting items are excluded (Q2(c): no).
- Many items reference spec requirements in `spec.md` (FR-006, FR-011, FR-012, FR-013, FR-014) and success criteria (SC-001..)

## Requirement Completeness

- [x] CHK001 - Are plugin manifest requirements fully specified (fields, types, validation rules) and traceable to a manifest schema file? [Completeness, Spec §FR-006]
- [x] CHK002 - Is the management UI upload flow and its acceptance criteria documented (allowed file types, ABI target, reject conditions)? [Completeness, Spec §FR-005, FR-011]
- [x] CHK003 - Is the expected behaviour when enabling/disabling a plugin explicitly defined (timing, state sync with UI, notification to clients)? [Completeness, Spec §FR-007, FR-009, SC-002]
- [x] CHK004 - Is the invocation model for plugin commands documented (who may invoke, how commands are addressed, error response format)? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK005 - Is the term "manifest_version" and the supported manifest schema versions explicitly defined, including how version mismatches are handled? [Clarity, Spec §FR-006]
- [x] CHK006 - Is the expected error response contract for plugin load failures and command invocation failures clearly specified (status codes, error codes, user-facing message vs operator logs)? [Clarity, Spec §FR-010, FR-004]
- [x] CHK007 - Are requirements for acceptable plugin file types and how the server detects wrong ABI (ELF vs others) concretely specified with examples? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK008 - Do manifest requirements, upload endpoint requirements, and C++ loader expectations align (same field names, same schema) without conflicting type definitions? [Consistency, Spec §FR-006, Plan §Project Structure]
- [x] CHK009 - Is the command input/output schema format used by the server consistent across the manifest, OpenAPI contracts, and the client help expectations? [Consistency, Spec §FR-006, Plan §Phase 1]

## Acceptance Criteria Quality (Measurability)

- [x] CHK010 - Are measurable thresholds present where applicable (e.g., SC-001 message latency, SC-002 enable propagation time) and linked to test strategies? [Measurability, Spec §SC-001, SC-002]
- [x] CHK011 - Is there a clear acceptance criterion that invalid plugin uploads must be rejected and must not crash the server (testable via specific inputs)? [Measurability, Spec §SC-004, FR-011]
- [x] CHK012 - Is there an acceptance criterion requiring manifest schema validation (e.g., tools or schema file and example invalid manifests to test rejection)? [Measurability, Spec §FR-006]

## Scenario Coverage (Primary / Alternate / Exception / Recovery)

- [x] CHK013 - Are primary flows documented: upload→enable→invoke and disable→invoke (including expected timings and notifications)? [Coverage, Spec §FR-006, FR-007]
- [x] CHK014 - Are exception flows documented: plugin load failure due to ABI mismatch, missing symbol, or manifest error, and is the expected operator-visible message defined? [Exception, Spec §Edge Cases]
- [x] CHK015 - Is recovery behavior specified for a plugin that crashes at runtime (unload, operator notification, client-facing error)? [Recovery, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK016 - Are requirements specified for concurrent uploads, including how name collisions and duplicate plugin IDs are handled? [Edge Case, Spec §FR-005]
- [x] CHK017 - Are requirements specified for malformed manifests that are syntactically valid JSON but semantically invalid (missing required `commands` entry)? [Edge Case, Spec §FR-006]
- [x] CHK018 - Is the emergency kill-switch behaviour specified (what it disables precisely, whether it logs, whether it triggers client notifications)? [Edge Case, Spec §Security Note]

## Non-Functional Requirements (Security / Observability)

- [x] CHK019 - Does the spec require minimal runtime guards (manifest validation, input validation per command input_schema, timeouts on plugin calls) even in the experimental/open-uploads configuration? [Security (Mandatory minimal), Spec §FR-006, FR-013, FR-014]
- [x] CHK020 - Is the management UI authentication requirement (basic auth for MVP) documented with how credentials are configured and protected (note: TLS recommended)? [Security, Spec §FR-012]
- [x] CHK021 - Are logging and audit requirements defined for uploads (uploader IP, timestamp, file checksum) and command invocations for forensic purposes? [Observability, Spec §FR-010]
- [x] CHK022 - Is the monitoring/alerting requirement described for anomalous plugin behaviour (crashes, high error rates) and is a point-of-contact/operator escalation defined? [Observability, Spec §Security note]

## Dependencies & Assumptions

- [x] CHK023 - Are the platform assumptions (Linux x86_64) explicitly documented and required validation steps for ABI enforced as part of the upload flow? [Assumption, Spec §FR-011]
- [x] CHK024 - Is the decision to load plugins in-process documented with associated risks and mitigations (e.g., optional helper-process mode noted as future work)? [Assumption, Spec §FR-013]

## Ambiguities & Conflicts

- [x] CHK025 - Does the spec explicitly state the command permission model (currently "everyone") and identify if/when this policy should change? [Ambiguity, Spec §FR-014]
- [x] CHK026 - Are there any conflicting statements between the UI behavior described and the server lifecycle requirements (e.g., UI allows delete while server still holds a reference)? [Conflict, Spec §FR-009]

## Traceability

- [x] CHK027 - Is a traceability/reference scheme required and defined so that ≥80% of checklist items include a `Spec §FR-xxx` or `Spec §SC-xxx` reference? [Traceability]
- [x] CHK028 - Are requirement IDs (FR-###) linked to acceptance tests or task IDs so each requirement is verifiable during release gating? [Traceability]

## Final sanity checks (Release-gate specifics)

- [x] CHK029 - Are instructions for operator rollback/uninstall of plugins specified and measurable (steps, expected outcomes)? [Release Gate, Coverage]
- [x] CHK030 - Is there a documented list of what must be present before permitting open uploads in an environment (isolation, monitoring, operator permissions)? [Release Gate, Security]

---

Validation summary and remaining follow-ups

- Present artifacts that satisfy checklist references:
	- `specs/001-websocket-plugin-server/contracts/manifest_schema.json`
	- `specs/001-websocket-plugin-server/contracts/commands.json`
	- `specs/001-websocket-plugin-server/contracts/error_schema.json`
	- `specs/001-websocket-plugin-server/contracts/openapi.yaml`
	- Example manifests in `specs/001-websocket-plugin-server/contracts/examples/`
	- Minimal web server and `/api/commands` route at `server/web/src/` and a test at `server/web/test/commands.test.js`

- Small follow-ups recommended (tracked in `tasks.md`):
	1. Implement manifest validation unit tests and server-side manifest validation hooks.
	2. Implement a minimal kill-switch endpoint and add monitoring hooks.
	3. Add operator runbook snippets for rollback/uninstall.

If you want I can implement follow-ups (1) and (2) next and mark those tasks completed.

---

Checklist file: `specs/001-websocket-plugin-server/checklists/security.md`
Item count: 30 (CHK001..CHK030)

Reminder: This checklist tests the written requirements (completeness, clarity, consistency, measurability) — it intentionally avoids implementation test wording ("verify", "test", "confirm").

## Implementation notes (automated edits)

- [x] Web-side rate-limiter implemented: `server/web/src/rate_limiter.js` and middleware wired to management endpoints in `server/web/src/index.js`. Tests added at `server/web/test/rate_limit.test.js` and verified (mocha: 1 test observes 429 behavior).
- [x] Emergency kill-switch API implemented and persisted: `server/web/src/routes/admin.js` with persistence under `server/web/data/kill_switch.json`. Tests added at `server/web/test/admin.test.js` and `server/web/test/admin_persistence.test.js`.

These notes document run-time controls implemented in the web management layer. The kill-switch enforcement at the socket runtime (C++ `server/socket/`) is pending and tracked as a high-priority task in `specs/001-websocket-plugin-server/tasks.md` (wire kill-switch into plugin invocation path).

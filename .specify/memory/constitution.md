# web-socket-chat-v2 Constitution
<!--
Sync Impact Report
- Version change: [UNSET] -> 1.0.0
- Modified principles: placeholder template -> 5 concrete principles (Code Quality, Testing Standards, UX Consistency, Performance Requirements, Observability & Versioning)
- Added sections: Development Workflow, Quality Gates
- Removed sections: generic placeholder tokens replaced
- Templates requiring updates: .specify/templates/plan-template.md (⚠ pending - requires filling Language/Version + Performance Goals), .specify/templates/spec-template.md (⚠ pending - requires FR clarifications), .specify/templates/tasks-template.md (✅ aligned - generic guidance still applicable)
- Follow-up TODOs: Confirm RATIFICATION_DATE; review plan-template Language/Version and Primary Dependencies entries
-->

## Core Principles

### I. Code Quality (NON-NEGOTIABLE)
All production code MUST be clear, minimal, and reviews MUST verify readability, appropriate decomposition, and absence of unnecessary complexity.

- Rule: Each PR must include a short design note (2–5 lines) describing the change and why it is structured that way.
- Rule: Public interfaces (functions, modules, endpoints) MUST have concise docstrings/comments explaining inputs, outputs, error modes.
- Rationale: This repository is small and prompt-driven; clarity keeps prompts and automation reliable.

### II. Testing Standards (NON-NEGOTIABLE)
Testing is mandatory and test-first where practical. Tests are the contract for behavior.

- Rule: Unit tests MUST cover business logic with clear arrange/act/assert structure.
- Rule: Integration/contract tests MUST exist for cross-component message flows (e.g., WebSocket handshake, message broadcast).
- Rule: When adding features, include at least one unit test and one integration-level scenario (can be lightweight).
- Rationale: Automation templates assume tests for gating; failing tests must be fixed before merging.

### III. User Experience Consistency (SHOULD)
User-facing behavior (message formats, error messages, client-server flows) MUST be consistent.

- Rule: Message payloads (over WebSocket) MUST be JSON objects with a `type` and `payload` fields, unless a new contract is explicitly introduced and documented.
- Rule: Errors delivered to clients MUST include a machine-readable `code` and human `message`.
- Rationale: Consistent contracts make it easier for automated prompts and scripts to reason about features and for tests to assert behavior.

### IV. Performance Requirements (SHOULD)
The project targets lightweight real-time chat scenarios; changes MUST avoid regressions that materially increase resource usage.

- Rule: For server components, p95 latency targets SHOULD be documented in the plan for any feature that affects message delivery. If unknown, add TODO in plan-template.
- Rule: Avoid naïve O(n^2) loops on message fan-out; prefer streaming/batching for broadcasts when scaling beyond small user counts.
- Rationale: Performance expectations must be explicit so prompts and plans can include testable success criteria.

### V. Observability & Versioning (MUST / SHOULD)
All runtime components SHOULD emit structured logs and basic metrics. Versioning MUST follow semantic versioning for releases and migration plans.

- Rule: Use structured logging (JSON lines) or clearly documented log format. Key events: connection open/close, authorization failures, broadcast failures.
- Rule: Versioning: follow MAJOR.MINOR.PATCH. Bump MAJOR for breaking API/contract changes. Document migrations in plan-template when bumping MAJOR.
- Rationale: Observability and versioning help with automated validation and constitution checks in templates.

## Development Workflow & Constraints

- This project uses prompt-driven automation under `.github/prompts/` and task/run templates under `.specify/`.
- There are no detected language/runtime manifests in the repo root. Before adding runnable code, determine language and add a manifest (`package.json`, `pyproject.toml`, etc.) with minimal dependencies.
- Scripts placed under `.specify/scripts/` (bash or powershell) MAY be executed automatically by the editor; mark any destructive actions and require manual confirmation in PRs.

## Quality Gates

- PRs MUST include: description, tests added/updated, brief performance note (if applicable), and a constitution check entry summarizing compliance with the principles above.
- The `plan-template.md` includes an automated "Constitution Check" gate. Fill its fields (Language/Version, Primary Dependencies, Performance Goals) when creating plans.

## Release & Governance

- The constitution is the source of truth for development rules. Amendments require a documented plan and a PR that updates `.specify/memory/constitution.md` and any templates impacted.
- Amendment process: Propose amendment (PR) → Review by maintainers → Run `Constitution Check` in `plan-template.md` → Merge with at least one approving review.

**Version**: 1.0.0 | **Ratified**: TODO(RATIFICATION_DATE): confirm adoption date | **Last Amended**: 2025-10-22

## Governance
<!-- Example: Constitution supersedes all other practices; Amendments require documentation, approval, migration plan -->

All PRs/reviews MUST verify compliance with the Core Principles. Any deviation MUST include justification in the PR and an associated migration or mitigation plan.


**Version**: [CONSTITUTION_VERSION] | **Ratified**: [RATIFICATION_DATE] | **Last Amended**: [LAST_AMENDED_DATE]
<!-- Example: Version: 2.1.1 | Ratified: 2025-06-13 | Last Amended: 2025-07-16 -->

# research.md

**Purpose**: Resolve technical unknowns before design.

## Decisions

### Decision: C++ WebSocket library
- Choice: WebSocket++ (lightweight, header-only) or Boost.Beast. Recommendation: WebSocket++ for simpler integration and example code, but Boost.Beast has more active maintenance in some ecosystems.
- Rationale: WebSocket++ provides straightforward WebSocket server patterns and integrates with existing event loops. Boost.Beast is lower-level and powerful but requires more boilerplate.
- Alternatives considered: uWebSockets (high-performance, but more complex), custom lib.

### Decision: Plugin loading strategy
- Choice: In-process `dlopen` with guarded calls (MVP); provide optional helper-process mode later.
- Rationale: Matches user preference for instantaneous availability and minimal overhead. Requires strong validation and runtime guards.
- Alternatives considered: helper-process (safer), containers (secure but heavy).

### Decision: Manifest format
- Choice: Versioned JSON manifest with typed command signatures (as specified in spec Q1).
- Rationale: Easy for authors and machine-validated.

### Decision: Web server stack
- Choice: Node.js 18+ + Express for upload endpoints and management UI (Vite for frontend). Use `multer` for file uploads.
- Rationale: Fast to implement, widely-supported, easy to host.

## Research tasks

- T1: Document manifest schema examples and validation rules.
- T2: Prototype `dlopen` load/unload flow and error handling in C++.
- T3: Prototype WebSocket server handshake and message routing (WebSocket++ example).
- T4: Design upload storage layout and plugin metadata JSON layout.
- T5: Define runtime guard list (timeouts, input validation, rate limits) and how to implement in C++ server.

## Output

All `NEEDS CLARIFICATION` items from the spec have been resolved in this research document. Next: generate `data-model.md` and API contracts.

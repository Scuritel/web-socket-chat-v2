# T031: Helper-Process Plugin Isolation (Deferred)

**Status:** Planning Phase (Implementation Deferred to Future Release)  
**Priority:** P3 (Security Enhancement)  
**Estimated Effort:** 3-4 weeks  
**Risk Level:** High (Significant architectural change)

---

## Overview

This document outlines the approach for implementing plugin isolation via separate helper processes. This enhancement addresses the primary security concern of the current in-process plugin model, where malicious or buggy plugins can crash the main server or access arbitrary memory.

### Current State (MVP)

- Plugins loaded in-process using `dlopen()`
- Plugins run with full server privileges
- Plugin crashes can bring down entire server
- No memory isolation between plugins
- No resource limits per plugin

### Target State (With Isolation)

- Plugins run in separate child processes
- Inter-process communication (IPC) for command invocation
- Plugin crashes contained to child process
- Memory and CPU limits enforced per plugin
- Sandboxed filesystem access (chroot/namespaces)

---

## Architecture Design

### Process Model

```
┌────────────────────────────────────────────────────────────┐
│              Main WebSocket Server Process                  │
│  • Client connections                                       │
│  • Message routing                                          │
│  • Plugin process manager                                   │
│  • IPC coordinator                                          │
└───────────┬────────────────────────────────────────────────┘
            │
            │ Fork + IPC (Unix sockets or pipes)
            │
            ├──────────────┬──────────────┬──────────────┐
            ▼              ▼              ▼              ▼
     ┌──────────┐    ┌──────────┐   ┌──────────┐   ┌──────────┐
     │ Plugin 1 │    │ Plugin 2 │   │ Plugin 3 │   │ Plugin N │
     │ Process  │    │ Process  │   │ Process  │   │ Process  │
     └──────────┘    └──────────┘   └──────────┘   └──────────┘
```

### IPC Mechanisms (Evaluation)

| Mechanism | Pros | Cons | Recommendation |
|-----------|------|------|----------------|
| **Unix Domain Sockets** | Fast, bidirectional, reliable | Requires cleanup, file descriptor management | ✅ Recommended |
| **Named Pipes (FIFOs)** | Simple, POSIX standard | Unidirectional, requires two pipes | ⚠️ Backup option |
| **Shared Memory** | Fastest, no copying | Complex synchronization, security risks | ❌ Not recommended |
| **Message Queues** | POSIX standard, async | More complex API, limited size | ⚠️ Consider for high-throughput |

**Decision: Unix Domain Sockets**
- Fast enough for command invocation (< 1ms latency)
- Supports full duplex communication
- Well-understood error handling
- Works with poll/epoll for async I/O

---

## Implementation Tasks Breakdown

### Phase A: Process Management (Week 1-2)

#### Task A1: Plugin Process Launcher
**File:** `server/socket/src/plugin_process.h`, `plugin_process.cpp`  
**Scope:**
- `fork()` child processes for each enabled plugin
- Set up Unix domain socket pair for IPC
- Pass plugin binary path and manifest to child
- Monitor child process health (heartbeat)
- Restart crashed plugins automatically

**Interface:**
```cpp
class PluginProcess {
public:
    PluginProcess(std::string plugin_id, std::string binary_path);
    bool start();
    void stop();
    bool is_alive();
    std::string send_command(const std::string& command, const std::string& params);
    
private:
    pid_t child_pid_;
    int socket_fd_;
    std::string plugin_id_;
    std::atomic<bool> running_;
};
```

**Test Criteria:**
- ✓ Plugin process launches successfully
- ✓ IPC socket established
- ✓ Child death detected and logged
- ✓ Parent continues after child crash

---

#### Task A2: IPC Protocol Definition
**File:** `specs/001-websocket-plugin-server/contracts/ipc_protocol.md`  
**Scope:**
- Define message format (binary or JSON)
- Command invocation request/response
- Heartbeat/keepalive messages
- Shutdown signals

**Example Protocol (JSON over socket):**
```json
// Request (parent → child)
{
  "type": "invoke",
  "request_id": "uuid-1234",
  "command": "echo",
  "params": {"message": "hello"}
}

// Response (child → parent)
{
  "type": "response",
  "request_id": "uuid-1234",
  "status": "ok",
  "result": {"output": "hello"}
}

// Heartbeat (bidirectional)
{
  "type": "ping"
}
{
  "type": "pong"
}
```

---

#### Task A3: Plugin Helper Binary
**File:** `server/socket/src/plugin_helper_main.cpp`  
**Scope:**
- Standalone executable launched by parent
- Loads plugin `.so` via `dlopen()`
- Listens on IPC socket for commands
- Executes plugin functions in isolation
- Sends responses back to parent

**Entry Point:**
```cpp
int main(int argc, char* argv[]) {
    // Parse args: plugin_id, binary_path, socket_fd
    // Load plugin
    // Enter event loop: read commands, execute, send responses
    // Clean up on SIGTERM
}
```

---

### Phase B: Security Hardening (Week 2-3)

#### Task B1: Resource Limits (rlimit)
**File:** `server/socket/src/plugin_process.cpp`  
**Scope:**
- Set CPU time limits (`RLIMIT_CPU`)
- Set memory limits (`RLIMIT_AS`, `RLIMIT_DATA`)
- Set file descriptor limits (`RLIMIT_NOFILE`)
- Prevent core dumps (`RLIMIT_CORE = 0`)

**Implementation:**
```cpp
void PluginProcess::set_resource_limits() {
    struct rlimit rl;
    
    // Max 1GB memory
    rl.rlim_cur = rl.rlim_max = 1024 * 1024 * 1024;
    setrlimit(RLIMIT_AS, &rl);
    
    // Max 60 seconds CPU time
    rl.rlim_cur = rl.rlim_max = 60;
    setrlimit(RLIMIT_CPU, &rl);
    
    // Max 64 file descriptors
    rl.rlim_cur = rl.rlim_max = 64;
    setrlimit(RLIMIT_NOFILE, &rl);
}
```

---

#### Task B2: Filesystem Sandboxing (chroot)
**File:** `server/socket/src/plugin_process.cpp`  
**Scope:**
- Create isolated directory per plugin
- `chroot()` child process to plugin directory
- Mount read-only binaries
- No access to parent filesystem

**Requirements:**
- Root privileges required for `chroot()`
- Alternative: Linux namespaces (`unshare(CLONE_NEWNS)`)
- Consider container runtime (runc, crun) for stronger isolation

**Recommendation:** Use Linux namespaces instead of chroot (unprivileged)

---

#### Task B3: Seccomp-BPF Syscall Filtering
**File:** `server/socket/src/seccomp_filter.cpp`  
**Scope:**
- Whitelist allowed syscalls (read, write, mmap, etc.)
- Block dangerous syscalls (ptrace, mount, reboot)
- Apply filter after plugin load, before command execution

**Example:**
```cpp
void install_seccomp_filter() {
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL);
    
    // Allow safe syscalls
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(read), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(write), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(mmap), 0);
    // ... add more allowed syscalls
    
    seccomp_load(ctx);
}
```

**Dependency:** `libseccomp-dev` package

---

### Phase C: Integration & Testing (Week 3-4)

#### Task C1: Update Plugin Loader Interface
**File:** `server/socket/src/plugin_loader.h`  
**Scope:**
- Refactor `load_plugin()` to use `PluginProcess` instead of `dlopen()`
- Update `execute_command()` to use IPC instead of direct function call
- Maintain backward compatibility (feature flag?)

**Migration Strategy:**
- Add `--isolation-mode=process|inprocess` flag
- Default to `inprocess` for MVP compatibility
- Switch to `process` after validation

---

#### Task C2: Performance Testing
**File:** `specs/001-websocket-plugin-server/tests/perf/isolation_benchmark.py`  
**Scope:**
- Measure IPC latency vs in-process latency
- Test with 10, 50, 100 plugins
- Identify bottlenecks (socket buffering, serialization)

**Acceptance Criteria:**
- p95 latency increase < 50ms (acceptable trade-off for security)
- Memory overhead < 10MB per plugin process
- No deadlocks under concurrent load

---

#### Task C3: Integration Tests
**File:** `server/socket/tests/plugin_isolation_test.py`  
**Scope:**
- Test plugin crash doesn't affect parent
- Test resource limits enforced (memory bomb, infinite loop)
- Test IPC reconnection after child restart
- Test cleanup on parent shutdown

**Test Cases:**
- ✓ Plugin crashes (SIGSEGV) → parent continues
- ✓ Plugin exceeds memory limit → killed, parent notified
- ✓ Plugin timeout → parent kills child after 30s
- ✓ Multiple plugins run concurrently without interference

---

## Dependencies & Requirements

### Build Dependencies
- POSIX-compliant OS (Linux preferred, macOS compatible)
- C++17 compiler with `<sys/socket.h>`, `<sys/resource.h>`
- `libseccomp-dev` (Linux only, optional for syscall filtering)

### Runtime Requirements
- Sufficient file descriptors for IPC sockets (`ulimit -n 1024+`)
- Memory for child processes (1GB per plugin * N plugins)
- `/proc` filesystem mounted (for process monitoring)

### Backward Compatibility
- Maintain `--isolation-mode=inprocess` flag for testing
- Document migration path in `OPERATOR_GUIDE.md`
- Provide rollback procedure if issues arise

---

## Risks & Mitigation

| Risk | Impact | Probability | Mitigation |
|------|--------|-------------|------------|
| Performance regression | High | Medium | Benchmark early, optimize IPC protocol |
| IPC deadlock | High | Low | Implement timeouts, heartbeat monitoring |
| Child process zombies | Medium | Medium | Proper `waitpid()` handling, SIGCHLD handler |
| Increased memory usage | Medium | High | Document resource requirements, monitor usage |
| Platform compatibility | Medium | Low | Test on Linux (primary), macOS, Cygwin |

---

## Alternatives Considered

### Option 1: Language-Based Isolation (WebAssembly)
**Pros:**
- Strong sandboxing guarantees
- Cross-platform
- No IPC overhead

**Cons:**
- Requires rewriting plugins in WASM-compatible language
- Limited C++ library support
- Runtime dependency (WAMR, Wasmtime)

**Decision:** Rejected (too disruptive for existing plugins)

---

### Option 2: Container-Based Isolation (Docker/Podman)
**Pros:**
- Industry-standard isolation
- Built-in resource limits
- Filesystem sandboxing

**Cons:**
- High overhead (100MB+ per container)
- Requires Docker daemon
- Complex orchestration

**Decision:** Consider for future (T032)

---

### Option 3: User Namespace Isolation (Linux only)
**Pros:**
- Lightweight
- No root privileges required
- Good filesystem isolation

**Cons:**
- Linux-specific (no macOS/Windows)
- Kernel version requirements (3.8+)

**Decision:** Use as enhancement to helper-process model (Phase B2)

---

## Success Criteria

- [ ] Plugin crash does not affect main server
- [ ] Resource limits enforced (memory, CPU, FDs)
- [ ] IPC latency < 50ms p95
- [ ] All existing plugins work with isolation mode
- [ ] Documentation updated with new architecture
- [ ] Integration tests pass 100%

---

## Timeline Estimate

| Phase | Duration | Deliverables |
|-------|----------|--------------|
| **Phase A** | 2 weeks | Process management, IPC protocol, plugin helper binary |
| **Phase B** | 1 week | Resource limits, sandboxing, seccomp filtering |
| **Phase C** | 1 week | Integration, testing, documentation |
| **Buffer** | 1 week | Bug fixes, performance tuning |
| **Total** | 4-5 weeks | Production-ready isolation system |

---

## Next Steps

1. **Proof of Concept (PoC):**
   - Implement minimal `PluginProcess` class
   - Fork child, establish IPC socket
   - Execute single command via IPC
   - Measure latency

2. **Architecture Review:**
   - Review design with security team
   - Validate resource limits are sufficient
   - Decide on seccomp vs no seccomp

3. **Implementation Kickoff:**
   - Assign tasks to engineers
   - Set up feature branch: `feature/plugin-isolation`
   - Create tracking issues in GitHub

4. **Incremental Rollout:**
   - Beta testing with internal plugins
   - Gradual migration from in-process to isolated
   - Monitor performance and stability

---

## References

- [seccomp-bpf Documentation](https://www.kernel.org/doc/html/latest/userspace-api/seccomp_filter.html)
- [Linux Namespaces Man Page](https://man7.org/linux/man-pages/man7/namespaces.7.html)
- [Unix Domain Sockets Tutorial](https://beej.us/guide/bgipc/html/multi/unixsock.html)
- [setrlimit(2) Man Page](https://man7.org/linux/man-pages/man2/setrlimit.2.html)

---

**Document Version:** 1.0  
**Author:** Platform Engineering Team  
**Date:** 2025-10-22  
**Status:** Planning Phase - Implementation Deferred

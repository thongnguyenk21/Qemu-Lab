# Code Convention — qemu-lab

---

# Part 1 — Documentation Style

Quy tắc chung:
- Comment **trước** hàm, **không comment trong thân hàm**
- Thân hàm phải tự giải thích qua tên biến, tên hàm rõ ràng
- Comment dạng **brief**: chức năng, params, return — ngắn gọn, đủ hiểu
- Ngôn ngữ comment: **English**

---

## Rust

### Function / Method

```rust
/// Start a VM from config, return handle to running instance.
///
/// # Params
/// - `config` — VM definition (arch, memory, kernel, rootfs)
///
/// # Returns
/// - `Ok(VmHandle)` — VM started, ready for commands
/// - `Err` — boot failed or QEMU process error
pub async fn start(&self, config: &VmConfig) -> Result<VmHandle> {
}
```

```rust
/// Send QMP command and wait for response.
///
/// # Params
/// - `cmd` — QMP command name (e.g. "query-status")
/// - `args` — optional JSON arguments
///
/// # Returns
/// - `Ok(Value)` — parsed JSON response from QEMU
/// - `Err` — connection lost or invalid response
pub async fn execute(&self, cmd: &str, args: Option<Value>) -> Result<Value> {
}
```

```rust
/// Wrap user command with debug tool invocation.
///
/// # Params
/// - `cmd` — original command to run in guest
///
/// # Returns
/// Wrapped command string (e.g. "valgrind --xml=yes ./app")
fn wrap_command(&self, cmd: &str) -> String {
}
```

### Hàm đơn giản — 1 dòng là đủ

```rust
/// Parse arch string ("x86_64", "aarch64") into Arch enum.
fn parse_arch(s: &str) -> Result<Arch> {
}

/// Check if VM has finished booting by polling serial output.
async fn poll_boot_status(&self, vm: &VmHandle) -> Result<bool> {
}

/// Kill QEMU process and cleanup resources.
pub async fn stop(&self, name: &str) -> Result<()> {
}
```

### Struct

```rust
/// Running VM instance with process handle and QMP connection.
pub struct VmHandle {
    pub name: String,
    pub arch: Arch,
    pub pid: u32,
    qmp: QmpClient,
}
```

```rust
/// VM definition loaded from TOML config.
#[derive(Debug, Clone, Deserialize)]
pub struct VmConfig {
    pub name: String,
    pub arch: Arch,
    pub memory: String,
    pub smp: u32,
    pub kernel: KernelConfig,
    pub rootfs: RootfsConfig,
}
```

### Enum

```rust
/// Target CPU architecture for QEMU.
#[derive(Debug, Clone, Copy)]
pub enum Arch {
    X86_64,
    Aarch64,
    Riscv64,
    Mips64,
}

/// Current state of a managed VM.
pub enum VmState {
    /// Config loaded, not yet started
    Stopped,
    /// QEMU process running, waiting for boot
    Booting,
    /// Guest OS ready, accepting commands
    Running,
    /// VM paused via QMP
    Paused,
}
```

### Trait

```rust
/// Debug tool plugin interface.
/// Each tool (GDB, valgrind, strace...) implements this trait.
#[async_trait]
pub trait DebugToolPlugin: Send + Sync {
    /// Tool display name (e.g. "valgrind", "gdb").
    fn name(&self) -> &str;

    /// Architectures this tool supports.
    fn supported_archs(&self) -> &[Arch];

    /// Install/configure tool inside guest VM.
    async fn setup(&self, vm: &VmHandle) -> Result<()>;

    /// Wrap command with tool invocation.
    ///
    /// # Params
    /// - `cmd` — original command
    ///
    /// # Returns
    /// Modified command string with tool prefix/flags
    fn wrap_command(&self, cmd: &str) -> String;

    /// Collect debug output/artifacts after execution.
    ///
    /// # Returns
    /// - `Ok(DebugReport)` — parsed results
    /// - `Err` — collection failed
    async fn collect_results(&self, vm: &VmHandle) -> Result<DebugReport>;
}
```

### Module header

```rust
//! QMP client for QEMU Machine Protocol.
//!
//! Handles JSON-over-unix-socket communication with QEMU instances.
//! Supports command execution, event subscription, and VM introspection.
```

---

## C

### Function

```c
/**
 * @brief Open virtio-serial channel to host.
 * @param device_path  path to virtio-serial device
 * @return fd on success, -1 on error
 */
int proto_open(const char *device_path)
{
}
```

```c
/**
 * @brief Read one message from host.
 * @param fd   communication channel fd
 * @param msg  output message struct (caller-allocated)
 * @return 0 on success, -1 on error or EOF
 */
int proto_recv(int fd, message_t *msg)
{
}
```

```c
/**
 * @brief Send command stdout to host.
 * @param fd    communication channel fd
 * @param id    command ID (matches host request)
 * @param data  output data string
 * @param len   data length in bytes
 * @return 0 on success, -1 on write error
 */
int proto_send_out(int fd, const char *id, const char *data, size_t len)
{
}
```

```c
/**
 * @brief Fork and execute command, capture stdout/stderr.
 * @param id       command ID for response matching
 * @param command  shell command string
 * @param handle   output handle (caller-allocated)
 * @return 0 on success, -1 on fork/pipe error
 */
int exec_start(const char *id, const char *command, exec_handle_t *handle)
{
}
```

```c
/**
 * @brief Send file content to host.
 * @param fd    communication channel fd
 * @param id    command ID
 * @param path  file path inside guest
 * @return 0 on success, -1 on error (file not found / read error)
 */
int proto_send_file(int fd, const char *id, const char *path)
{
}
```

### Hàm đơn giản — 1 dòng là đủ

```c
/** @brief Send exit code to host. */
int proto_send_exit(int fd, const char *id, int code);

/** @brief Send pong response to host keepalive. */
int proto_send_pong(int fd);

/** @brief Signal agent ready to host. */
int proto_send_ready(int fd);

/** @brief Wait for child process, return exit code. */
int exec_wait(exec_handle_t *handle);
```

### Static (private) functions — vẫn cần brief

```c
/** @brief Read one line from fd into buf. Return length or -1. */
static int read_line(int fd, char *buf, size_t max)
{
}

/** @brief Write formatted string to fd. Return 0 or -1. */
static int send_fmt(int fd, const char *fmt, ...)
{
}
```

### Struct / Enum

```c
/** Host-to-guest message types. */
typedef enum {
    MSG_CMD,      /**< Execute a command */
    MSG_PUT,      /**< Receive file from host */
    MSG_GET,      /**< Send file to host */
    MSG_PIN,      /**< Keepalive ping */
    MSG_UNKNOWN
} msg_type_t;

/** Parsed message from host. */
typedef struct {
    msg_type_t type;
    char id[PROTO_MAX_ID];        /**< Command ID for response matching */
    char payload[PROTO_MAX_LINE]; /**< Command string or file path */
    uint64_t size;                /**< File size (MSG_PUT only) */
} message_t;

/** Running child process handle. */
typedef struct {
    pid_t pid;
    int stdout_fd;
    int stderr_fd;
    char id[PROTO_MAX_ID];  /**< Matching command ID */
} exec_handle_t;
```

### File header

```c
/**
 * @file protocol.c
 * @brief Host <-> Guest communication over virtio-serial.
 *
 * Line-based protocol: CMD, PUT, GET, PIN from host.
 * OUT, ERR, EXIT, FILE, RDY, PON from guest.
 */
```

---

## Documentation Style — Tóm tắt

| Quy tắc | Chi tiết |
|----------|----------|
| Vị trí comment | **Trước** hàm/struct/enum. **Không bao giờ** trong thân hàm |
| Hàm đơn giản | 1 dòng brief là đủ |
| Hàm >= 2 params | Brief + `@param` / `# Params` + `@return` / `# Returns` |
| Return value | Mô tả ý nghĩa từng case (success / error) |
| Struct | 1 dòng brief. `/**< */` cho field cần giải thích |
| Enum | 1 dòng brief. `/**< */` cho variant cần giải thích |
| Trait (Rust) | Brief cho trait + brief cho mỗi method |
| Module / File | Brief + mô tả ngắn nếu module phức tạp |
| Ngôn ngữ | English |
| Rust syntax | `///` và `//!` (rustdoc) |
| C syntax | `/** @brief @param @return */` (Doxygen) |

---

# Part 2 — Production Checklist

Checklist kiểm tra trước khi merge code vào main. Áp dụng cho cả Rust và C.

## 1. Variable Declaration & Initialization

- [ ] All variables declared at the top of the function, before any logic
- [ ] Every variable initialized at declaration: `int n = 0`, `char *p = NULL`, `struct Foo f = {0}`
- [ ] No re-declaration of variables in nested scopes
- [ ] No unused variables

## 2. Control Flow

- [ ] Every `if` / `else if` / `else` block uses `{}` — including single-line bodies
- [ ] No empty `if`/`else` branches
- [ ] `switch` has a `default` case
- [ ] No fallthrough in `switch` without explicit comment `/* fallthrough */`
- [ ] Loops have a clear exit condition — no infinite loop without a documented reason

## 3. Error Handling

- [ ] Every function call return value is checked — no ignored returns
- [ ] Error messages are specific: describe what failed and with what value (e.g. `"open /etc/foo failed: %s"`) — not generic (`"error"`, `"failed"`)
- [ ] Every error path returns or propagates the error — no silent swallowing
- [ ] `errno` / error code captured immediately after the failing call, before any other call resets it
- [ ] System calls (`malloc`, `open`, `read`, `write`, `pthread_*`, etc.) all checked

## 4. Pointer Safety

- [ ] Every pointer checked for `NULL` before dereference
- [ ] Pointer set to `NULL` after `free()` — no dangling pointers
- [ ] No pointer arithmetic past array bounds
- [ ] String buffers always null-terminated; `strncpy` / `snprintf` used instead of `strcpy` / `sprintf`
- [ ] `sizeof` used on the type/variable, not a hardcoded number

## 5. Resource Management — No Leaks

- [ ] Every `malloc` / `calloc` / `realloc` has a matching `free` on all exit paths
- [ ] Every `open` / `socket` / `fopen` has a matching `close` / `fclose` on all exit paths
- [ ] Every lock acquired (`pthread_mutex_lock`, etc.) is released on all exit paths — including error paths
- [ ] File descriptors not duplicated or forgotten across function boundaries
- [ ] `goto cleanup` pattern used when a function has multiple resources to release

## 6. Concurrency — Race & Mutex

- [ ] Every shared variable accessed under the correct mutex / rwlock
- [ ] No double-lock (same mutex locked twice without unlock)
- [ ] Lock granularity is minimal — critical section as small as possible
- [ ] No blocking call (I/O, sleep) inside a locked section
- [ ] Thread creation / join checked for errors
- [ ] No read of shared state without lock, even for a single field

## 7. Code Style & Formatting

- [ ] No inline comments inside function bodies — logic must be self-explanatory
- [ ] Blank line between logical blocks (declarations, setup, main logic, cleanup)
- [ ] Line length ≤ 100 characters
- [ ] Consistent indentation — no mixed tabs and spaces
- [ ] No trailing whitespace
- [ ] One statement per line

## 8. Logging

- [ ] Log messages and CLI output in English
- [ ] Log level is appropriate: `DEBUG` for internals, `INFO` for normal flow, `WARN` for recoverable issues, `ERROR` for failures
- [ ] No sensitive data (keys, passwords, tokens, PII) in logs
- [ ] Log includes enough context: function name, relevant IDs, error value

## 9. Code Duplication

- [ ] No copy-pasted blocks — extract to a helper function when logic repeats ≥ 2 times
- [ ] Constants defined once (`#define` / `const`) — no magic numbers
- [ ] No duplicate struct fields or parallel arrays that hold the same data

## 10. Code Quality — Static Analysis

- [ ] No static analysis blocker or critical issues
- [ ] No dead code (unreachable branches, unused functions)
- [ ] No commented-out code committed to the repo
- [ ] Cyclomatic complexity per function ≤ 10
- [ ] Function length ≤ 60 lines (excluding blank lines and braces)
- [ ] No `TODO` / `FIXME` left in production code

## 11. Security

- [ ] No unbounded `scanf`, `gets`, `strcpy` — use size-bounded alternatives
- [ ] User / external input validated and sanitized before use
- [ ] No format string vulnerability (`printf(user_input)` → use `printf("%s", user_input)`)
- [ ] File paths validated — no path traversal
- [ ] Integer overflow checked before arithmetic on untrusted values

## 12. Build & Integration

- [ ] Code compiles with `-Wall -Wextra` and zero warnings (C)
- [ ] `cargo clippy` zero warnings (Rust)
- [ ] `cargo fmt --check` pass (Rust)
- [ ] No hardcoded absolute paths in source — use config or relative paths
- [ ] New files added to `Makefile` / build system
- [ ] All dependencies regenerated if source changed

# qemu-lab

## Overview

**qemu-lab** is an open, extensible QEMU-based virtual machine management system with integrated debugging tools. It manages VMs across multiple CPU architectures and kernel versions, with a long-term goal of becoming a full automation testing framework.

Think of it as: **QEMU orchestrator + debug suite + kernel test lab**.

Similar systems: kernelci.org, LKFT, Fuego — built from scratch for learning and customization.

## Architecture

```
              Host (Rust)                          Guest VM
┌─────────────────────────────────┐    ┌──────────────────────────┐
│  CLI (clap) / TUI (ratatui)    │    │                          │
│         │                       │    │    guest-agent (C)       │
│         ▼                       │    │    ~50KB static binary   │
│  ┌─────────────────────────┐    │    │                          │
│  │   VM Manager (tokio)    │    │    │  • receive files         │
│  │   • lifecycle           │    │    │  • exec with debug tools │
│  │   • snapshot            │    │    │  • stream output         │
│  │   • pool                │    │    │  • collect artifacts     │
│  ├─────────────────────────┤    │    │                          │
│  │   QMP Client            │◄───┼────┤                          │
│  │   (JSON over unix sock) │    │    └──────────────────────────┘
│  ├─────────────────────────┤    │
│  │   Debug Controller      │    │    Supported Architectures:
│  │   • GDB, strace         │    │    • x86_64  (KVM/HVF accel)
│  │   • valgrind, sanitizers│    │    • aarch64 (virt machine)
│  │   • perf, ftrace, kgdb  │    │    • riscv64 (virt machine)
│  │   • coredump            │    │    • mips64  (malta)
│  ├─────────────────────────┤    │
│  │   Deploy Pipeline       │    │
│  │   • cross-compile       │    │
│  │   • transfer (9p/SSH)   │    │
│  ├─────────────────────────┤    │
│  │   Test Framework        │    │
│  │   • matrix runner       │    │
│  │   • result aggregation  │    │
│  └─────────────────────────┘    │
└─────────────────────────────────┘
```

## Tech Stack

### Host-side (Rust)
- **Language:** Rust (2021 edition)
- **Async runtime:** tokio
- **CLI:** clap (derive)
- **TUI:** ratatui (planned)
- **Serialization:** serde + serde_json + toml
- **Config format:** TOML
- **Database:** rusqlite (SQLite for test results, VM metadata)
- **Process management:** tokio::process
- **OS interaction:** nix crate (POSIX syscalls)
- **Error handling:** anyhow + thiserror
- **Logging:** tracing + tracing-subscriber

### Guest-side (C)
- **Language:** C11
- **Libc:** musl (static linking, tiny binary)
- **Build:** Makefile with cross-compilation targets
- **Protocol:** simple line-based protocol over virtio-serial or vsock

### Infrastructure
- **Image building:** Buildroot, debootstrap
- **CI:** GitHub Actions (planned)
- **QEMU:** 8.0+

## Directory Structure

```
qemu-lab/
├── CLAUDE.md                   # ← Project context for AI assistants
├── Cargo.toml                  # Rust workspace root
├── Cargo.lock
│
├── crates/
│   ├── vmctl/                  # CLI binary crate
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── main.rs         # Entry point
│   │       └── commands/
│   │           ├── mod.rs
│   │           ├── run.rs      # `vmctl run` — deploy & run binary in VM
│   │           ├── matrix.rs   # `vmctl matrix` — arch×kernel matrix
│   │           ├── vm.rs       # `vmctl vm start/stop/list/snapshot`
│   │           └── image.rs    # `vmctl image pull/build/list`
│   │
│   ├── qemu-lab-core/          # Core library crate
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── vm/
│   │       │   ├── mod.rs
│   │       │   ├── manager.rs  # VM lifecycle
│   │       │   ├── qmp.rs      # QMP protocol client
│   │       │   ├── pool.rs     # VM pool for parallel runs
│   │       │   └── config.rs   # VM config (TOML → QEMU args)
│   │       │
│   │       ├── arch/
│   │       │   ├── mod.rs      # Arch trait + registry
│   │       │   ├── x86_64.rs
│   │       │   ├── aarch64.rs
│   │       │   ├── riscv64.rs
│   │       │   └── mips64.rs
│   │       │
│   │       ├── debug/
│   │       │   ├── mod.rs      # DebugTool trait + controller
│   │       │   ├── gdb.rs
│   │       │   ├── strace.rs
│   │       │   ├── valgrind.rs
│   │       │   ├── sanitizer.rs
│   │       │   ├── perf.rs
│   │       │   ├── ftrace.rs
│   │       │   ├── kgdb.rs
│   │       │   ├── coredump.rs
│   │       │   └── report.rs   # Parse & format debug output
│   │       │
│   │       ├── deploy/
│   │       │   ├── mod.rs
│   │       │   ├── cross_compile.rs
│   │       │   ├── transfer.rs # virtio-9p / SSH / serial
│   │       │   └── agent.rs    # Guest agent communication
│   │       │
│   │       ├── image/
│   │       │   ├── mod.rs
│   │       │   ├── kernel.rs   # Kernel binary registry
│   │       │   ├── rootfs.rs   # Rootfs builder
│   │       │   └── registry.rs # Image metadata
│   │       │
│   │       └── test/
│   │           ├── mod.rs
│   │           ├── runner.rs   # Execute tests in VMs
│   │           ├── matrix.rs   # Matrix test orchestration
│   │           └── report.rs   # Result aggregation
│   │
│   └── qemu-lab-tui/           # TUI binary crate (Phase 5)
│       ├── Cargo.toml
│       └── src/
│           └── main.rs
│
├── guest-agent/                # C guest agent (cross-compiled)
│   ├── Makefile
│   ├── src/
│   │   ├── main.c              # Entry point
│   │   ├── protocol.c          # Host communication protocol
│   │   ├── protocol.h
│   │   ├── executor.c          # Run commands with debug wrappers
│   │   ├── executor.h
│   │   ├── collector.c         # Collect artifacts (core, logs)
│   │   └── collector.h
│   └── build/                  # Cross-compiled binaries per arch
│       ├── guest-agent-x86_64
│       ├── guest-agent-aarch64
│       ├── guest-agent-riscv64
│       └── guest-agent-mips64
│
├── configs/
│   ├── machines/               # VM template configs (.toml)
│   ├── tests/                  # Test suite definitions (.toml)
│   └── debug-profiles/         # Pre-configured debug combos (.toml)
│
├── scripts/
│   ├── build-rootfs.sh         # Build minimal rootfs
│   └── fetch-kernels.sh        # Download pre-built kernels
│
└── docs/                       # Documentation
```

## Key Concepts

### 1. VM Config (TOML)
Each VM is defined in a `.toml` file under `configs/machines/`:
```toml
[vm]
arch = "aarch64"
cpu = "cortex-a72"
memory = "1G"
smp = 4

[kernel]
path = "kernels/linux-6.1/Image"
cmdline = "console=ttyAMA0 root=/dev/vda rw"

[rootfs]
path = "images/debian-arm64.qcow2"
overlay = true

[network]
type = "user"
ports = ["2222:22"]

[debug]
gdb = true
gdb_port = 1234
```

### 2. Debug Tools (Trait-based Plugin System)
Each debug tool implements the `DebugTool` trait in `crates/qemu-lab-core/src/debug/mod.rs`:
```rust
#[async_trait]
pub trait DebugTool: Send + Sync {
    fn name(&self) -> &str;
    fn supported_archs(&self) -> &[Arch];
    async fn setup(&self, vm: &Vm) -> Result<()>;
    fn wrap_command(&self, cmd: &str) -> String;
    async fn collect_results(&self, vm: &Vm) -> Result<DebugReport>;
}
```

### 3. Debug Profiles
Pre-configured combinations in `configs/debug-profiles/`:
- `memory-hunt.toml` → asan + valgrind + coredump
- `performance.toml` → perf + ftrace
- `kernel-dev.toml` → kgdb + ftrace + coredump

### 4. Guest Agent Protocol
Simple line-based protocol over virtio-serial:
```
HOST → GUEST:  CMD <id> <command>\n
GUEST → HOST:  OUT <id> <data>\n
GUEST → HOST:  ERR <id> <data>\n
GUEST → HOST:  EXIT <id> <code>\n
GUEST → HOST:  FILE <id> <path> <size>\n<data>
```

### 5. Matrix Testing
```bash
vmctl matrix ./app --arch x86_64,aarch64 --kernel 5.15,6.1,6.6 --debug asan
```

## Development Phases

| Phase | Weeks | Focus |
|-------|-------|-------|
| 1     | 1-4   | Core VM manager, QMP client, multi-arch boot |
| 2     | 5-8   | Deploy pipeline, cross-compile, GDB integration |
| 3     | 9-12  | Debug tools (strace, valgrind, sanitizers, perf) |
| 4     | 13-16 | Test framework, matrix testing |
| 5     | 17+   | TUI dashboard, CI integration, reporting |

## Coding Conventions

### Rust
- Rust 2021 edition
- `tokio` for all async I/O
- `anyhow::Result` for application errors, `thiserror` for library errors
- Each arch backend and debug tool is a separate module implementing a trait
- `serde` derive for all config structs
- Tests with `#[tokio::test]`
- `clippy` clean, `rustfmt` formatted

### C (guest-agent)
- C11 standard
- musl libc, static linking
- No dynamic allocation where possible
- Simple, auditable code — this runs inside guest VMs

## CLI Commands (planned)

```bash
vmctl vm start <name>          # Start a VM
vmctl vm stop <name>           # Stop a VM
vmctl vm list                  # List all VMs
vmctl vm snapshot <name>       # Create snapshot

vmctl run ./binary --arch <arch> --kernel <ver>              # Run in VM
vmctl run ./binary --arch <arch> --debug gdb                 # Run with GDB
vmctl run ./binary --arch <arch> --debug strace,valgrind     # Multiple tools
vmctl run ./binary --arch <arch> --profile memory-hunt       # Debug profile

vmctl matrix ./binary --arch x86_64,aarch64 --kernel 5.15,6.1  # Matrix run

vmctl image pull <name>        # Download pre-built image
vmctl image build <config>     # Build custom rootfs
```

## Dependencies

- Rust 1.75+ (for async trait stabilization)
- QEMU 8.0+ (with qemu-system-* for target architectures)
- C cross-compilation toolchains (for guest-agent)
  - Linux: gcc-aarch64-linux-gnu, gcc-riscv64-linux-gnu, etc.
  - macOS: via Homebrew or Docker
- musl toolchain (for static guest-agent binaries)
- Optional: KVM (Linux) or HVF (macOS) for acceleration

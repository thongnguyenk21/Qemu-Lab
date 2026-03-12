# TODO — qemu-lab

---

## Phase 1 — Core VM Manager (Week 1-4)

- [ ] Cài Rust toolchain (`curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh`)
- [ ] Cài QEMU (`brew install qemu`)
- [ ] Init Cargo workspace + 3 crates (`vmctl`, `qemu-lab-core`, `qemu-lab-tui`)
- [ ] `core/arch` — Arch enum + ArchBackend trait + x86_64/aarch64 backend
- [ ] `core/vm/config` — VmConfig struct, parse TOML config
- [ ] `core/vm/qmp` — QMP client (async JSON over unix socket, tokio)
- [ ] `core/vm/manager` — VM lifecycle: start / stop / snapshot
- [ ] CLI `vmctl` — clap commands: `vm start`, `vm stop`, `vm list`
- [ ] Test boot VM x86_64 từ CLI
- [ ] Test boot VM aarch64 từ CLI
- [ ] `core/vm/pool` — VM pool management cho parallel runs

## Phase 2 — Deploy Pipeline + GDB (Week 5-8)

- [ ] `core/deploy/transfer` — file transfer vào guest (virtio-9p / SSH)
- [ ] `core/deploy/cross_compile` — cross-compile binary cho target arch
- [ ] `core/debug/mod` — DebugTool trait + DebugController
- [ ] `core/debug/gdb` — GDB remote debugging integration
- [ ] Cross-compile guest-agent C cho x86_64 + aarch64 (musl static)
- [ ] Tích hợp guest-agent vào VM boot flow (auto-deploy)

## Phase 3 — Debug Tools (Week 9-12)

- [ ] `core/debug/strace` — syscall tracing
- [ ] `core/debug/valgrind` — memory error detection
- [ ] `core/debug/sanitizer` — ASan / UBSan / TSan wrapper
- [ ] `core/debug/perf` — performance profiling + flamegraph
- [ ] `core/debug/ftrace` + `core/debug/kgdb` — kernel debug tools
- [ ] `core/debug/coredump` — core dump collection & auto-analysis
- [ ] `core/debug/report` — unified report parser + formatter
- [ ] CLI `vmctl run --debug <tools>` — deploy + debug flow end-to-end

## Phase 4 — Test Framework (Week 13-16)

- [ ] `core/test/runner` + `core/test/matrix` — matrix testing arch x kernel
- [ ] CLI `vmctl matrix` — chạy matrix test, output bảng kết quả
- [ ] `core/image` — kernel / rootfs registry, download, build
- [ ] `scripts/build-rootfs.sh` + `scripts/fetch-kernels.sh`

## Phase 5 — Polish & Release (Week 17+)

- [ ] TUI dashboard (ratatui) — VM list, debug output, test results
- [ ] Setup GitHub repo + CI (cargo test, clippy, fmt, guest-agent build)
- [ ] Viết docs — README, usage guide, architecture overview

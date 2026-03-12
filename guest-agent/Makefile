# guest-agent cross-compilation Makefile
# Produces tiny static binaries for each target architecture

CC_x86_64   ?= x86_64-linux-musl-gcc
CC_aarch64  ?= aarch64-linux-musl-gcc
CC_riscv64  ?= riscv64-linux-musl-gcc
CC_mips64   ?= mips64-linux-musl-gcc

CFLAGS  = -std=c11 -Wall -Wextra -Werror -Os -static
LDFLAGS = -static -s
SRC     = src/main.c src/protocol.c src/executor.c src/collector.c
BUILDDIR = build

ARCHS = x86_64 aarch64 riscv64 mips64

.PHONY: all clean $(ARCHS)

all: $(ARCHS)

x86_64:
	@mkdir -p $(BUILDDIR)
	$(CC_x86_64) $(CFLAGS) $(SRC) -o $(BUILDDIR)/guest-agent-x86_64 $(LDFLAGS)
	@echo "Built: $(BUILDDIR)/guest-agent-x86_64 ($$(wc -c < $(BUILDDIR)/guest-agent-x86_64) bytes)"

aarch64:
	@mkdir -p $(BUILDDIR)
	$(CC_aarch64) $(CFLAGS) $(SRC) -o $(BUILDDIR)/guest-agent-aarch64 $(LDFLAGS)
	@echo "Built: $(BUILDDIR)/guest-agent-aarch64 ($$(wc -c < $(BUILDDIR)/guest-agent-aarch64) bytes)"

riscv64:
	@mkdir -p $(BUILDDIR)
	$(CC_riscv64) $(CFLAGS) $(SRC) -o $(BUILDDIR)/guest-agent-riscv64 $(LDFLAGS)
	@echo "Built: $(BUILDDIR)/guest-agent-riscv64 ($$(wc -c < $(BUILDDIR)/guest-agent-riscv64) bytes)"

mips64:
	@mkdir -p $(BUILDDIR)
	$(CC_mips64) $(CFLAGS) $(SRC) -o $(BUILDDIR)/guest-agent-mips64 $(LDFLAGS)
	@echo "Built: $(BUILDDIR)/guest-agent-mips64 ($$(wc -c < $(BUILDDIR)/guest-agent-mips64) bytes)"

clean:
	rm -rf $(BUILDDIR)

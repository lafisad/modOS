# modOS Build System

CC = gcc
AS = nasm
LD = ld
RUSTC = cargo
QEMU = qemu-system-x86_64

CFLAGS = -m32 -fno-stack-protector -nostdlib -nostdinc -fno-builtin -fno-pie -no-pie -mno-red-zone
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T assembly/linker.ld

KERNEL_OBJS = kernel/kernel.o kernel/module.o
MODULE_OBJS = \
	module/boot/boot.o \
	module/bootstrap/bootstrap.o \
	module/init/init.o \
	module/stager/stager.o \
	module/shell/shell.o \
	module/shell/parser/parser.o \
	module/shell/interpreter/interpreter.o
BOOT_OBJS = assembly/boot.o
RUST_LIB = modScript/target/release/libmodscript_parser.a

.PHONY: all core asm rust modules clean run test info

# Build everything
all: core asm rust modules
	@echo "=== Linking everything together ==="
	@echo "Command: $(LD) $(LDFLAGS) -o modos.bin $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS) -LmodScript/target/release -lmodscript_parser"
	$(LD) $(LDFLAGS) -o modos.bin $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS) -LmodScript/target/release -lmodscript_parser
	@echo "=== modOS build complete! ==="
	@echo "Output: modos.bin"
	@echo "Size: $(shell stat -c%s modos.bin 2>/dev/null || stat -f%z modos.bin 2>/dev/null || echo "unknown") bytes"

# Build just the core kernel (C files)
core: $(KERNEL_OBJS)
	@echo "=== Core kernel built ==="

# Build just the assembly
asm: $(BOOT_OBJS)
	@echo "=== Assembly built ==="

# Build just the Rust library (optional)
rust: $(RUST_LIB)
	@echo "=== Rust library built ==="

# Build modules (C files under module/ we need now)
modules: $(MODULE_OBJS)
	@echo "=== Modules built ==="

# Build kernel objects
kernel/kernel.o: kernel/kernel.c kernel/module.h kernel/types.h
	@echo "=== Compiling kernel.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

kernel/module.o: kernel/module.c kernel/module.h kernel/types.h
	@echo "=== Compiling module.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

# Build boot assembly
assembly/boot.o: assembly/boot.asm
	@echo "=== Assembling boot.asm ==="
	@echo "Command: $(AS) $(ASFLAGS) $< -o $@"
	$(AS) $(ASFLAGS) $< -o $@
	@echo "Created: $@"

# Build shell module objects
module/boot/boot.o: module/boot/boot.c kernel/module.h kernel/types.h
	@echo "=== Compiling module boot.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

module/bootstrap/bootstrap.o: module/bootstrap/bootstrap.c kernel/module.h kernel/types.h
	@echo "=== Compiling module bootstrap.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

module/init/init.o: module/init/init.c kernel/module.h kernel/types.h
	@echo "=== Compiling module init.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

module/stager/stager.o: module/stager/stager.c kernel/module.h kernel/types.h
	@echo "=== Compiling module stager.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"
module/shell/shell.o: module/shell/shell.c kernel/module.h kernel/types.h
	@echo "=== Compiling module shell.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

module/shell/parser/parser.o: module/shell/parser/parser.c kernel/module.h kernel/types.h
	@echo "=== Compiling module parser.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

module/shell/interpreter/interpreter.o: module/shell/interpreter/interpreter.c kernel/module.h kernel/types.h
	@echo "=== Compiling module interpreter.c ==="
	@echo "Command: $(CC) $(CFLAGS) -c $< -o $@"
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "Created: $@"

# Build Rust modScript parser
modScript/target/release/libmodscript_parser.a:
	@echo "=== Building Rust modScript parser ==="
	@echo "Command: cd modScript && cargo build --release"
	cd modScript && cargo build --release
	@echo "Rust parser built successfully"

# Build basic kernel without Rust (for testing)
basic: core asm modules
	@echo "=== Linking basic kernel (no Rust) ==="
	@echo "Command: $(LD) $(LDFLAGS) -o modos.bin $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS)"
	$(LD) $(LDFLAGS) -o modos.bin $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS)
	@echo "Basic kernel linked successfully"

# Run in QEMU
run: modos.bin
	@echo "=== Starting modOS in QEMU ==="
	@echo "Command: $(QEMU) -kernel $< -serial stdio"
	$(QEMU) -kernel $< -serial stdio

# Run in QEMU with alternative boot method
run-alt: modos.bin
	@echo "=== Starting modOS in QEMU (alternative method) ==="
	@echo "Command: $(QEMU) -hda $< -serial stdio"
	$(QEMU) -hda $< -serial stdio

# Run in QEMU with debug output
run-debug: modos.bin
	@echo "=== Starting modOS in QEMU (with debug) ==="
	@echo "Command: $(QEMU) -kernel $< -serial stdio -d int -D qemu.log"
	$(QEMU) -kernel $< -serial stdio -d int -D qemu.log

run-nographics: modos.bin
	@echo "=== Starting modOS in QEMU (no graphics) ==="
	@echo "Command: $(QEMU) -kernel $< -serial stdio -nographic"
	$(QEMU) -kernel $< -serial stdio -nographic

# Test build
test: modos.bin
	@echo "=== Testing build ==="
	@echo "Build successful: $<"
	@echo "File type: $(shell file $< 2>/dev/null || echo "unknown")"
	@echo "Architecture: $(shell readelf -h $< 2>/dev/null | grep "Machine:" || echo "unknown")"

clean:
	@echo "=== Cleaning build artifacts ==="
	@echo "Removing: $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS) modos.bin"
	rm -f $(KERNEL_OBJS) $(MODULE_OBJS) $(BOOT_OBJS) modos.bin
	@echo "Cleaning Rust build..."
	cd modScript && cargo clean
	@echo "Clean complete!"

# Show build info
info:
	@echo "=== modOS Build Information ==="
	@echo "Compiler: $(CC) $(shell $(CC) --version | head -n1)"
	@echo "Assembler: $(AS) $(shell $(AS) --version | head -n1)"
	@echo "Linker: $(LD) $(shell $(LD) --version | head -n1)"
	@echo "Rust: $(RUSTC) $(shell $(RUSTC) --version)"
	@echo "QEMU: $(QEMU) $(shell $(QEMU) --version | head -n1)"
	@echo ""
	@echo "CFLAGS: $(CFLAGS)"
	@echo "ASFLAGS: $(ASFLAGS)"
	@echo "LDFLAGS: $(LDFLAGS)"
	@echo ""
	@echo "Kernel objects: $(KERNEL_OBJS)"
	@echo "Boot objects: $(BOOT_OBJS)"
	@echo "Rust library: $(RUST_LIB)"
	@echo ""
	@echo "Available targets:"
	@echo "  make core    - Build just the C kernel files"
	@echo "  make asm     - Build just the assembly"
	@echo "  make rust    - Build just the Rust library"
	@echo "  make basic   - Build kernel without Rust (for testing)"
	@echo "  make all     - Build everything with Rust"
	@echo "  make run     - Run in QEMU"
	@echo "  make clean   - Clean everything"

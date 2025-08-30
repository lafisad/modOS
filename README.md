# modOS

A module-based operating system designed for emergency customization scenarios.

## Overview

modOS is a "break glass in case of emergency" operating system that's:
- **Useless by default** - requires customization to be useful
- **Completely modular** - every component can be enabled/disabled
- **Runtime configurable** - modScript allows hot-reloading of system configuration
- **Emergency toolkit** - when you need something completely custom and controlled

## Architecture

- **Kernel**: C-based core with module system
- **modScript**: C-based configuration language parser
- **Modules**: Pluggable system components (init, bootstrap, boot, stager, shell)
- **User Override**: Magic bit system for runtime configuration control

## Building

### Prerequisites

- GCC (with x86_64 support)
- NASM (Netwide Assembler)
- Rust (cargo)
- QEMU (for testing)

### Build Commands

```bash
# Build everything
make all

# Test build
make test

# Clean build artifacts
make clean
```

## Running in QEMU

```bash
# Build and run
make run
```

## Project Structure

```
modOS/
├── kernel/           # Core kernel components
├── module/           # Module system and modules
│   ├── init/        # System initialization
│   ├── bootstrap/   # Bootstrapping
│   ├── boot/        # Boot process
│   ├── stager/      # Module staging
│   └── shell/       # Shell system
│       ├── interpreter/
│       └── parser/
├── modScript/        # C-based configuration parser
├── assembly/         # Boot assembly code
└── docs/            # Documentation
```

## modScript

modScript is the configuration language that drives the entire system:

```modlst.ms
begin CONFIG modlst
in modlst begin ENTRY boot
in modlst in boot begin DESC "Boot process module"
in modlst in boot begin STATE "ENABLED"
end CONFIG modlst
```

## Development Status

- **Phase**: Project Setup
- **Status**: Ready for QEMU testing
- **Next**: Implement actual modScript parsing logic

## License

See [LICENSE](LICENSE) file for details.

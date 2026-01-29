# Architecture Emulator (archemu)

**My personal processor emulator project to learn CPU architecture through building and exploration.**

I'm building this tool to understand different processor architectures (RISC-V, ARM, x86, etc.) without requiring access to physical hardware. By building an emulator from scratch, I'm gaining deep insight into how CPUs actually work at the instruction level.

If you're interested in learning about CPU architecture the same way, you're welcome to follow along, fork this, or use it as a reference.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Status](https://img.shields.io/badge/Status-Design%20Phase-orange.svg)](#project-status)

## Why I'm Building This

**I want to learn how CPUs work by building one.**

Instead of only reading about registers, instruction sets, and execution models in textbooks, I'm:
- **Writing the code** that implements these concepts
- **Seeing them in action** by running actual assembly programs
- **Experimenting easily** by trying different ISAs and features
- **Debugging visually** using an interactive terminal interface to watch execution step-by-step

I'm starting with RISC-V (cleanest ISA for learning), then planning to add ARM, x86, and potentially custom ISAs. Each ISA will be independent, so I can understand their differences in depth.

## What I'm Learning

- **ISA Design**: How different architectures (RISC-V, ARM, x86) structure their instruction sets
- **Processor Fundamentals**: Registers, memory, fetch-decode-execute cycle, addressing modes
- **Assembly Language**: Write and run real RISC-V, ARM, or x86 programs
- **System Architecture**: Memory management, interrupt handling, privilege levels (eventually)
- **Software Design**: How to structure complex systems with clean architecture and design patterns

## Why This Approach Works

1. **No Hardware Needed**: I can study any ISA without owning the actual processor
2. **Instant Feedback**: Run programs and see results immediately
3. **Deep Understanding**: Implementing instruction execution forces me to understand exactly how it works
4. **Easy Experimentation**: Modify behavior, add features, explore "what if" scenarios
5. **Learn by Building**: More effective than reading because I have to solve real problems

## Quick Start

### Prerequisites
- **C++17 compiler** (GCC 7+, Clang 6+, or MSVC 2017+)
- **CMake 3.10+**
- **ftxui** (automatically downloaded by CMake)
- **Google Test** (automatically downloaded by CMake)

### Build Instructions

#### Linux / macOS
```bash
cd /path/to/archemu
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

#### Windows (MSVC)
```bash
cd \path\to\archemu
mkdir build
cd build
cmake -G "Visual Studio 16 2019" ..
cmake --build . --config Release
```

### Run the Emulator
```bash
# Run with GUI
./archemu

# Or run a RISC-V program directly
./archemu path/to/program.bin
```

## Usage Examples (Planned Features - When Built)

### 1. Interactive Debugging Session
```bash
$ ./archemu
> load examples/factorial.bin
> run
[UI shows registers, memory, execution progress]
> step
> step
> step
[Watch registers change in real-time]
```

### 2. Command-Line Execution
```bash
$ ./archemu my_program.bin --trace --memory-size=1M
```

### 3. Programmatic Use (from C++ code)
```cpp
#include "app/emulator.h"

// Create emulator with 1MB memory
Emulator emulator(1024 * 1024);

// Load program
emulator.loadBinary("program.bin");

// Select RISC-V ISA plugin
if (!emulator.selectISA("RISC-V RV32I")) {
    std::cerr << "RISC-V plugin not found\n";
    return 1;
}

// Execute program
while (!emulator.isHalted()) {
    emulator.step();
}

// Inspect results
for (int i = 0; i < 32; i++) {
    std::cout << "x" << i << " = " << emulator.getRegister(i) << "\n";
}
```

## How This Project Works

I've designed the architecture so that it's easy for me to add new ISAs without constantly modifying core code:

```
Core Emulator (ISA-agnostic)
├── Memory system
├── Register storage
├── CPU execution skeleton
└── Plugin loader

ISA Plugins (I can swap between these)
├── RISC-V (I'm starting here - cleanest ISA)
├── ARM32 (I'll add this to compare)
├── x86-32 (I'll add this to understand CISC)
└── Custom ISA (I might try implementing one)

UI & Tools
├── Interactive debugger
├── Register/memory inspector
└── Binary loader
```

This way I can study one ISA deeply, then add another to understand the differences. The same core code runs any ISA plugin.

## Directory Structure

Here's how I've organized the code:

```
archemu/
├── docs/
│   ├── design/          # Architecture and design docs
│   ├── plan/            # Project planning and task lists
│   └── theory/          # Deep dives on each ISA
│
├── include/
│   ├── core/            # Generic memory, CPU base, registers
│   ├── isas/            # ISA abstractions and RISC-V
│   ├── app/             # Emulator orchestration
│   └── ui/              # Terminal UI
│
├── src/
│   ├── core/            # Implementation of core components
│   ├── isas/riscv/      # RISC-V ISA implementation
│   ├── app/             # Binary loader, plugin manager
│   ├── ui/              # Terminal interface with ftxui
│   └── main.cpp         # Entry point
│
├── tests/               # Unit and integration tests
├── examples/            # Sample RISC-V programs
└── CMakeLists.txt       # Build configuration
```

## Architecture Overview

The emulator uses a **modular, plugin-based architecture** with clear separation of concerns:

```
┌─────────────────────────────────────┐
│    Terminal UI (ftxui)              │
│  - Registers, Memory, Status        │
│  - Keyboard input handling          │
└─────────────────────────────────────┘
              ▲
              │ (Observer Pattern)
              │
┌─────────────────────────────────────┐
│  Emulator (App Layer)               │
│  - Program loading                  │
│  - Execution control                │
│  - Plugin management                │
└─────────────────────────────────────┘
              ▲
              │
    ┌─────────┴─────────┐
    │                   │
┌───▼────────┐   ┌──────▼──────┐
│ Core Libs  │   │   ISA Plugin │
├────────────┤   ├─────────────┤
│ • Memory   │   │ • Decoder   │
│ • Regs     │   │ • Executor  │
│ • CPU Base │   │ • CPU impl  │
│ • Types    │   │ • Registers │
└────────────┘   └─────────────┘
 (Static lib)   (Shared object)
```

**Key Design Principles**:
- **Foundation Layer**: Generic, ISA-agnostic components
- **ISA Plugins**: Dynamically loaded, independent implementations
- **Clean Interfaces**: Well-defined contracts between layers
- **Template Method Pattern**: Consistent instruction execution flow
- **Observer Pattern**: Decoupled UI updates from emulation

For detailed architecture information, see [PLUGIN_ARCHITECTURE.md](docs/design/PLUGIN_ARCHITECTURE.md).

## Understanding RISC-V (Background)

The Architecture Emulator will implement **RISC-V RV32I** - the base 32-bit RISC-V instruction set. This subset is an excellent teaching tool because it's:

- **Simple**: Only 39 base instructions (vs 300+ for x86)
- **Regular**: Consistent instruction formats and semantics
- **Complete**: Enough to run real programs
- **Modern**: Designed from scratch with good architecture principles

### RISC-V RV32I Includes:

- **32 General-Purpose Registers** (x0-x31): x0 is hardwired zero, x1 is return address
- **39 Base Instructions** across 6 types:
  - **R-type**: Register-to-register operations (ADD, SUB, AND, OR, XOR, etc.)
  - **I-type**: Register-immediate operations (ADDI, ANDI, SLLI, SRLI, etc.)
  - **S-type**: Store to memory (SW, SH, SB)
  - **B-type**: Conditional branches (BEQ, BNE, BLT, BGE, etc.)
  - **U-type**: Upper immediate (LUI, AUIPC)
  - **J-type**: Jumps (JAL, JALR)

### Example RISC-V Program (Factorial)
```asm
# Calculate 5!
li x5, 5          # x5 = 5
li x6, 1          # x6 = 1 (accumulator)
loop:
    mul x6, x6, x5    # x6 = x6 * x5
    addi x5, x5, -1   # x5 = x5 - 1
    bne x5, x0, loop  # if x5 != 0, loop
# Result in x6: 120
```

For detailed RISC-V documentation, see [PHASE2_THEORY.md](docs/theory/PHASE2_THEORY.md).

## Testing (Planned)

Once implementation begins, the project will include comprehensive tests:

```bash
# Run all tests (once tests are written)
cd build
ctest --verbose

# Run specific test category
ctest -R memory       # Memory subsystem tests
ctest -R riscv        # RISC-V instruction tests
ctest -R integration  # End-to-end tests
```

**Target Test Coverage**:
- **Foundation Layer**: >85% (Memory, RegisterFile, CPU base)
- **RISC-V Layer**: >80% (Decoder, Executor, all 39 instructions)
- **Application Layer**: >70% (Loader, plugin system)
- **Overall**: >80% coverage on critical paths
- **Total**: 120+ tests planned

## Adding a New ISA Plugin (Future Capability)

One of the key design goals is to make adding new ISA implementations simple. Once the plugin system is built, new ISAs can be added like this:

### 1. Create Plugin Structure
```bash
mkdir -p src/isas/arm
touch src/isas/arm/{arm_definition.h,arm_definition.cpp,arm_decoder.cpp,arm_executor.cpp,arm_plugin_export.cpp}
```

### 2. Implement ISADefinition Interface
```cpp
class ArmDefinition : public ISADefinition {
public:
    std::string getName() const override { return "ARM32"; }
    int getBitWidth() const override { return 32; }
    
    std::unique_ptr<InstructionDecoder> createDecoder() override;
    std::unique_ptr<InstructionExecutor> createExecutor() override;
    std::unique_ptr<CPU> createCPU(Memory* mem, RegisterFile* regs) override;
    const std::vector<RegisterInfo>& getRegisters() const override;
};
```

### 3. Export Plugin Entry Point
```cpp
extern "C" {
    PluginMetadata ARCHEMU_PLUGIN_METADATA = {
        .name = "ARM32",
        .version = "1.0.0",
        .author = "Your Name",
        .abi_version = 1
    };
    
    ISADefinition* archemu_create_isa_definition() {
        return new ArmDefinition();
    }
    
    void archemu_destroy_isa_definition(ISADefinition* isa) {
        delete isa;
    }
}
```

### 4. Add to CMakeLists.txt
```cmake
add_library(archemu_arm_plugin SHARED
    src/isas/arm/arm_definition.cpp
    src/isas/arm/arm_decoder.cpp
    src/isas/arm/arm_executor.cpp
    src/isas/arm/arm_plugin_export.cpp
)

target_link_libraries(archemu_arm_plugin PUBLIC archemu_core)

set_target_properties(archemu_arm_plugin PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${ISA_PLUGINS_DIR}"
    PREFIX "libarchemu_"
    SUFFIX ".plugin${CMAKE_SHARED_LIBRARY_SUFFIX}"
)
```

This simple process will allow contributors to add ARM32, x86-32, MIPS, or custom ISAs without modifying the core emulator.

## Performance Goals

The Architecture Emulator is designed with performance in mind, targeting:

- **Instruction Execution**: <1μs per instruction (once implemented with -O3)
- **Plugin Loading**: ~13ms per ISA plugin at startup (one-time cost)
- **UI Rendering**: 60 FPS target with ftxui
- **Memory Overhead**: ~5-6MB with 3 ISA plugins (vs 15MB for monolithic approach)

These targets ensure the emulator is efficient enough for educational use while demonstrating memory-conscious design.

## Roadmap

The project is organized into 6 phases, each building on the previous:

### Phase 1: Foundation (Next) ⏳
- Core Memory, RegisterFile, CPU base class
- ISA abstraction interfaces
- Plugin loader infrastructure
- **Estimated**: 25 story points

### Phase 2: RISC-V ISA Implementation 📋
- All 39 RV32I instructions
- Instruction decoder
- Instruction executor
- RISC-V CPU implementation
- **Estimated**: 34 story points

### Phase 3: Application & UI 📋
- Binary loader (ELF/raw)
- Emulator orchestration
- Terminal UI with ftxui
- Plugin system integration
- **Estimated**: 36 story points

### Phase 4: Comprehensive Testing 📋
- 120+ unit and integration tests
- >80% code coverage
- CI/CD integration
- **Estimated**: 21 story points

### Phase 5: Documentation & Polish 📋
- Architecture documentation
- Plugin development guide
- Example RISC-V programs
- Contributing guidelines
- **Estimated**: 16 story points

### Phase 6: Advanced Features (Optional) 📋
- 64-bit RISC-V support
- RISC-V M extension (multiply/divide)
- ARM32 ISA plugin
- System call support
- **Estimated**: 34+ story points

## Project Status

**Current Phase**: Design and Architecture Complete ✅

I've finished the design and planning phase. The architecture is documented, project structure is defined, and all major design decisions have been made. 

### What's Done
✅ Complete architectural design  
✅ Module and layer definitions  
✅ Plugin system design  
✅ Design pattern documentation  
✅ Test strategy and coverage plan  
✅ API contracts defined  
✅ Example code architectures  

### What I'm Building Next (In Order)
1. **Phase 1: Foundation** (next) - Core memory, registers, CPU base class
2. **Phase 2: RISC-V ISA** - Instruction decoder, executor, all 39 RV32I instructions
3. **Phase 3: Application** - Binary loader, plugin system integration
4. **Phase 4: Terminal UI** - Interactive debugging with ftxui
5. **Phase 5: Testing** - 120+ tests, >80% coverage
6. **Phase 6: Polish** - Documentation, examples, refinement

## License

This project is licensed under the MIT License - see [LICENSE](LICENSE) file for details.


## Acknowledgments

- [RISC-V Foundation](https://riscv.org/) for the ISA specification
- [ftxui](https://github.com/ArthurSonzogni/FTXUI) for terminal UI framework
- [Google Test](https://github.com/google/googletest) for testing framework
- [CMake](https://cmake.org/) for build system

---

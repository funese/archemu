# Contributing Guide

Guidelines for contributing to the Lightweight Architecture Emulator project.

## Getting Started

1. **Fork** the repository on GitHub
2. **Clone** your fork locally:
   ```bash
   git clone https://github.com/yourusername/archemu.git
   cd archemu
   ```
3. **Create a branch** for your feature:
   ```bash
   git checkout -b feature/your-feature-name
   ```
4. **Set up development environment** (see [BUILD.md](BUILD.md))

## Code Style

### C++ Guidelines

- **Standard**: C++17 (minimum), C++20 features encouraged
- **Style**: Google C++ Style Guide with modifications

### Naming Conventions

```cpp
// Classes: PascalCase
class InstructionDecoder { };
class RiscVExecutor { };

// Functions/Methods: camelCase
void executeInstruction();
uint64_t readRegister();

// Variables: camelCase
uint32_t instructionCount;
Address programCounter;

// Constants: UPPER_SNAKE_CASE
const size_t MEMORY_SIZE = 65536;
const uint32_t INVALID_OPCODE = 0xFFFFFFFF;

// Enum classes: PascalCase
enum class InstructionType { ALU, Load, Store };

// Enum values: UPPER_SNAKE_CASE
enum class RegisterID { X0, X1, X2 };

// Member variables: (optional) trailing underscore
class CPU {
    uint64_t programCounter_;
};

// Namespaces: lowercase
namespace riscv { }
namespace arm { }
```

### Code Formatting

Use **clang-format** with the provided `.clang-format` configuration:

```bash
# Format a file
clang-format -i src/core/Memory.cpp

# Format entire directory
find src -name "*.cpp" -o -name "*.hpp" | xargs clang-format -i
```

### Header Organization

```cpp
#pragma once

// Standard library headers
#include <cstdint>
#include <vector>
#include <memory>

// Project headers
#include "core/Types.hpp"
#include "core/Memory.hpp"

namespace archemu {

// Forward declarations
class CPU;

// Constants
const size_t DEFAULT_MEMORY = 1024 * 1024;

// Class/Struct definitions
class MyClass {
public:
    // Public interface
    void publicMethod();
    
protected:
    // Protected interface
    virtual void protectedMethod() = 0;
    
private:
    // Private implementation
    void privateMethod();
};

} // namespace archemu
```

### Comments and Documentation

```cpp
// Use // for single-line comments
int x = 5;  // Simple comment

/* Use /* */ for multi-line explanations */

/**
 * Doxygen-style comments for public API
 * 
 * @param value The value to process
 * @return The processed result
 * @throws std::invalid_argument if value is negative
 */
uint32_t processValue(int32_t value);

// TODO: Document this behavior
// FIXME: Handle edge case for zero
// NOTE: This is inefficient but necessary for compatibility
// HACK: Temporary workaround for issue #42
```

## Development Workflow

### 1. Create a Feature Branch

```bash
git checkout -b feature/decoder-optimization
# or for bugfixes:
git checkout -b fix/register-overflow
```

### 2. Make Changes

- Keep commits atomic and focused
- Write descriptive commit messages:
  ```bash
  git commit -m "Add RiscV ADD instruction decoding
  
  - Implement decoding for R-type instruction format
  - Add validation for register fields
  - Add unit tests for ADD instruction
  
  Fixes #123"
  ```

### 3. Test Locally

```bash
cd build
cmake -DCMAKE_BUILD_TYPE=Debug \
      -DENABLE_TESTS=ON \
      -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror" ..
make -j$(nproc)
ctest --output-on-failure
```

### 4. Submit Pull Request

- Push your branch to your fork:
  ```bash
  git push origin feature/decoder-optimization
  ```
- Create a PR on GitHub with:
  - Clear title: "Add RISC-V M-extension multiply instructions"
  - Description of changes
  - Reference to related issues: "Fixes #123"
  - Test results showing new tests pass

## Types of Contributions

### New Features

1. **Start with design**: Discuss in an issue before coding
2. **Write tests first**: TDD approach preferred
3. **Implement feature**: Following code style
4. **Document**: Add comments and update relevant .md files
5. **Test thoroughly**: Unit tests + integration tests
6. **Submit PR**: Link to related issue

Example: Adding RISC-V F-extension (floating point)

```cpp
// First write tests in tests/unit/RiscVFloatingPointTests.cpp
TEST_F(RiscVDecoderTest, DecodeFloatingPointAdd) {
    // FADD.S f1, f2, f3
    uint32_t encoding = 0x00208553;
    Instruction instr = decoder.decode(encoding, 0);
    EXPECT_EQ(instr.type, InstructionType::ALU);
}

// Then implement in src/isas/riscv/instructions/FloatingPointInstructions.cpp
```

### Bug Fixes

1. **Write failing test**: Reproduce the bug
2. **Fix the code**: Minimal changes
3. **Verify test passes**: And doesn't break other tests
4. **Submit PR**: Include test case that would have caught bug

### Documentation

- Improve README.md, DESIGN.md, etc.
- Add code comments for complex logic
- Create examples and tutorials
- Fix typos and grammar

### Performance Improvements

1. **Benchmark first**: Show current performance
2. **Implement optimization**: Document why it helps
3. **Benchmark again**: Quantify improvement
4. **Keep behavior identical**: No behavior changes

## Testing Requirements

All contributions must include tests:

### Unit Test Checklist

- [ ] Tests for new public methods
- [ ] Tests for edge cases
- [ ] Tests for error conditions
- [ ] Tests pass locally
- [ ] Coverage > 80% for new code

### Integration Test Checklist

- [ ] Tests for feature interactions
- [ ] Tests with complete programs
- [ ] Tests pass locally
- [ ] CI/CD passes

### Test Command

```bash
# Run all tests with verbose output
ctest --verbose

# Run specific test
ctest -R RiscVDecoderTest --output-on-failure

# Generate coverage report
cmake -DCMAKE_CXX_FLAGS="--coverage" ..
make
ctest
gcov src/isas/riscv/RiscVDecoder.cpp
```

## Code Review Process

### For PRs You Receive

1. **Review code**: Does it follow guidelines?
2. **Check tests**: Are they comprehensive?
3. **Verify behavior**: Does it fix the issue?
4. **Request changes**: Be constructive and specific
5. **Approve and merge**: Once satisfied

Review comments:
```
Consider using std::optional here instead of pointer:
  - Clearer intent
  - Safer (no null checks needed)
```

### For PRs You Submit

- Address all review comments
- Don't force-push after reviews start
- Respond to feedback promptly
- Mark conversations as resolved once fixed

## Common Issues & Solutions

### Issue: My tests pass locally but fail in CI

**Solution**: Check for platform-specific issues
- Endianness differences
- Uninitialized variables
- Path separators (use forward slashes)
- Compiler-specific warnings

### Issue: Code style errors in CI

**Solution**: Format before pushing
```bash
clang-format -i <file>
```

### Issue: Memory leaks detected

**Solution**: Use ASAN to debug
```bash
cmake -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined" ..
make
./tests/unit/archemu-unit-tests
```

### Issue: Linking errors

**Solution**: Check CMakeLists.txt dependencies
```bash
# Clean and rebuild
rm -rf build
mkdir build && cd build
cmake ..
make VERBOSE=1
```

## Performance Considerations

When optimizing:

1. **Profile first**: Use appropriate tools
   ```bash
   # Linux
   perf record -g ./bin/archemu program.rv32
   perf report
   
   # macOS
   instruments -t "System Trace" ./bin/archemu program.rv32
   ```

2. **Measure impact**: Compare before/after
   ```bash
   # Benchmark: execute 1M instructions
   time ./bin/archemu big_program.rv32
   ```

3. **Avoid premature optimization**: Keep code readable

4. **Document tradeoffs**: Speed vs. memory vs. readability

## Security Considerations

- **No buffer overflows**: Use bounds checking
- **Validate input**: Check instruction encodings
- **Avoid undefined behavior**: Fix warnings
- **Use safe functions**: Prefer std::array over C arrays

Example:
```cpp
// BAD
void processInstruction(const uint8_t* data) {
    uint32_t opcode = *(uint32_t*)data;  // Unsafe cast
}

// GOOD
void processInstruction(const uint8_t* data, size_t len) {
    if (len < 4) throw std::invalid_argument("Too short");
    uint32_t opcode = *reinterpret_cast<const uint32_t*>(data);
}
```

## Documentation Requirements

### For New Features

1. **Code comments**: Explain "why", not "what"
2. **Header documentation**: Doxygen format
3. **Update DESIGN.md**: If architecture affected
4. **Update README.md**: If user-facing
5. **Example code**: If complex feature

### For ISA Extensions

1. **Update DESIGN.md**: Document instruction groups
2. **Create RiscVFExtension.md**: Detail the extension
3. **Document encoding**: Show instruction formats
4. **Add examples**: Sample assembly programs

## Commit Message Guidelines

```
<type>: <subject (50 chars max)>

<body (wrap at 72 chars)>

<footer>
```

Types:
- `feat`: New feature
- `fix`: Bug fix
- `refactor`: Code restructuring
- `perf`: Performance improvement
- `test`: Test additions/improvements
- `docs`: Documentation
- `chore`: Build, dependencies, etc.

Example:
```
feat: Implement RISC-V M-extension multiply instructions

Add support for MUL, MULH, MULHSU, MULHU instructions
- Implement decoding for M-extension opcodes
- Add execution logic with overflow handling
- Include unit tests for all mul variants
- Add integration tests with real programs

Fixes #45
```

## Release Process

1. **Update version**: Bump in CMakeLists.txt
2. **Update CHANGELOG.md**: Document all changes
3. **Update version info**: In code headers
4. **Create tag**: `git tag v1.0.0`
5. **Push tag**: `git push origin v1.0.0`
6. **Create release**: On GitHub with release notes

## Contact & Support

- **Issues**: Use GitHub Issues for bugs/features
- **Discussions**: Use GitHub Discussions for ideas
- **Security**: Report security issues privately
- **Code Review**: Request from maintainers

## Code of Conduct

- Be respectful and inclusive
- Welcome different perspectives
- Focus on the code, not the person
- Help others learn and improve
- Report violations to maintainers

## Resources

- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/)
- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
- [RISC-V ISA Spec](https://riscv.org/)
- [Effective Modern C++](https://www.oreilly.com/library/view/effective-modern-c/9781491908020/)

---

Thank you for contributing! 🚀

# Contributing to ZYOS

Thank you for your interest in contributing to ZYOS! This document provides guidelines and instructions for contributing.

## 📋 Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [How to Contribute](#how-to-contribute)
- [Coding Standards](#coding-standards)
- [Pull Request Process](#pull-request-process)
- [Testing](#testing)

---

## Code of Conduct

Please read our [Code of Conduct](CODE_OF_CONDUCT.md) before participating in the ZYOS community.

---

## Getting Started

### Prerequisites

- GCC or Clang compiler
- NASM assembler
- Git version control
- QEMU for testing (optional)
- Unix-like environment (Linux, macOS, WSL)

### Setting Up Development Environment

```bash
# Clone the repository
git clone https://github.com/zyos/zyos.git
cd zyos

# Create a branch for your feature
git checkout -b feature/your-feature-name

# Build the system
./build.sh setup
./build.sh all
```

---

## How to Contribute

### Reporting Bugs

1. **Check existing issues** - Search to see if the bug has been reported
2. **Create a new issue** - Use the bug report template
3. **Include details**:
   - Steps to reproduce
   - Expected behavior
   - Actual behavior
   - System information
   - Screenshots/logs if applicable

### Suggesting Features

1. **Check existing issues** - Ensure the feature hasn't been suggested
2. **Create a feature request** - Use the feature request template
3. **Describe the feature**:
   - What problem does it solve?
   - How should it work?
   - Any alternatives considered?

### Submitting Code

1. **Fork the repository**
2. **Create a branch** from `main`
3. **Make your changes**
4. **Test thoroughly**
5. **Submit a pull request**

---

## Coding Standards

### C Code Style

```c
/* Function documentation */
void function_name(type param1, type param2) {
    // Local variables first
    int local_var;
    
    // Code logic
    if (condition) {
        // Implementation
    }
}
```

#### Naming Conventions

- **Functions**: `snake_case` (e.g., `process_create`, `memory_alloc`)
- **Variables**: `snake_case` (e.g., `process_count`, `buffer_size`)
- **Constants**: `UPPER_SNAKE_CASE` (e.g., `MAX_PROCESSES`, `PAGE_SIZE`)
- **Types**: `snake_case_t` (e.g., `process_t`, `memory_region_t`)
- **Files**: `snake_case.c` / `snake_case.h`

#### Comments

- Use `/* */` for multi-line comments
- Use `//` for single-line comments
- Document all public functions
- Explain complex algorithms

### Shell Script Style

```bash
#!/bin/bash
# Script description

# Constants in UPPER_CASE
readonly VERSION="1.0.0"

# Functions use snake_case
my_function() {
    local var="$1"
    echo "$var"
}
```

### Commit Messages

Follow the [Conventional Commits](https://www.conventionalcommits.org/) specification:

```
feat: add virtual memory management
fix: resolve race condition in scheduler
docs: update kernel documentation
style: format code according to standards
refactor: restructure filesystem module
test: add unit tests for memory allocator
chore: update build configuration
```

---

## Pull Request Process

### Before Submitting

1. ✅ Code follows style guidelines
2. ✅ All tests pass
3. ✅ Documentation updated
4. ✅ No unnecessary changes
5. ✅ Commits are squashed/clean

### PR Template

```markdown
## Description
Brief description of changes

## Type of Change
- [ ] Bug fix
- [ ] New feature
- [ ] Breaking change
- [ ] Documentation update

## Testing
Describe how you tested the changes

## Checklist
- [ ] Code follows style guidelines
- [ ] Self-review completed
- [ ] Tests added/updated
- [ ] Documentation updated
- [ ] No merge conflicts
```

### Review Process

1. **Automated checks** - CI/CD pipeline runs
2. **Maintainer review** - Code review by maintainers
3. **Feedback** - Address any requested changes
4. **Approval** - At least one maintainer approval required
5. **Merge** - Squash and merge into main

---

## Testing

### Unit Tests

```bash
# Run all tests
./build.sh test

# Run specific test suite
make test-kernel
make test-drivers
```

### Integration Tests

```bash
# Test in QEMU
qemu-system-x86_64 -cdrom zyos.iso -m 2G

# Test specific component
./tests/run-integration.sh
```

### Manual Testing Checklist

- [ ] Boot process works
- [ ] All system calls functional
- [ ] Filesystem operations correct
- [ ] Network connectivity works
- [ ] Device drivers load properly
- [ ] No memory leaks
- [ ] Error handling works

---

## Areas Needing Contribution

### High Priority

- 🚨 Device drivers (GPU, WiFi, Audio)
- 🚨 Network stack improvements
- 🚨 Filesystem optimizations
- 🚨 Security enhancements

### Medium Priority

- ⚡ User interface improvements
- ⚡ Additional system utilities
- ⚡ Documentation
- ⚡ Test coverage

### Low Priority

- 🔧 Performance optimizations
- 🔧 Code cleanup
- 🔧 Localization
- 🔧 Example applications

---

## Questions?

- **General questions**: GitHub Discussions
- **Bug reports**: GitHub Issues
- **Security issues**: security@zyos.org
- **Chat**: Join our Discord/Slack

---

## Recognition

Contributors are recognized in:

- CONTRIBUTORS file
- Release notes
- Website contributors page
- Annual contributor highlights

---

Thank you for contributing to ZYOS! 🎉

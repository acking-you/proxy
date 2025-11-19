# VSCode C++ Development Environment Configuration Example

This repository is a configuration example fork of [microsoft/proxy](https://github.com/microsoft/proxy), demonstrating how to set up a modern C++ development environment in VSCode.


For more details about `proxy`.You can see [proxy-internals-en.md](./docs/proxy-internals-en.md) or [proxy-internals-zh.md](./docs/proxy-internals-zh.md).

## Configuration Overview

This project showcases the following best practices:

### 1. Clangd Configuration

Using LLVM 19 toolchain from Homebrew instead of the system default Apple Clang:

**`.vscode/settings.json`**
```json
{
  "clangd.path": "/opt/homebrew/opt/llvm@19/bin/clangd",
  "clangd.arguments": [
    "--background-index",
    "--clang-tidy",
    "--header-insertion=iwyu",
    "--completion-style=detailed",
    "--log=verbose",
    "--query-driver=/opt/homebrew/opt/llvm@19/bin/clang++",
    "--compile-commands-dir=${workspaceFolder}/build"
  ],
  "clangd.fallbackFlags": [
    "-I/opt/homebrew/opt/llvm@19/include/c++/v1",
    "--gcc-toolchain=/opt/homebrew/opt/llvm@19"
  ]
}
```

**`.clangd`**
```yaml
CompileFlags:
  CompilationDatabase: build
  Compiler: /opt/homebrew/opt/llvm@19/bin/clang++

Diagnostics:
  UnusedIncludes: None
  ClangTidy:
    Add: [performance-*, modernize-*, bugprone-*]
    Remove: [modernize-use-trailing-return-type]
    CheckOptions:
      ClangTidyBinary: /opt/homebrew/opt/llvm@19/bin/clang-tidy
```

### 2. Key Configuration Items

- **`Compiler`**: Forces the use of a specific compiler version
- **`--query-driver`**: Ensures clangd uses the correct compiler driver
- **`ClangTidyBinary`**: Explicitly specifies the clang-tidy path to avoid using the system default version
- **`--gcc-toolchain`**: Specifies the complete toolchain path

### 3. Why These Configurations Are Needed

macOS systems default to Apple Clang (typically an older version), which can cause:
- False positive compilation errors that don't actually exist
- Missing support for modern C++ features
- Mismatched clang-tidy versions

By explicitly configuring the complete LLVM toolchain path, you can:
- Use the latest language features and standard library
- Get accurate static analysis results
- Unify development and CI environments

## Quick Start

1. Install LLVM 19:
   ```bash
   brew install llvm@19
   ```

2. Install VSCode extension:
   - [clangd](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.vscode-clangd)

3. Clone and open the project:
   ```bash
   git clone https://github.com/microsoft/proxy.git
   cd proxy
   ```

4. Generate `compile_commands.json`:
   ```bash
   cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
   ```

5. Restart VSCode window to apply the configuration

## Original Proxy Library

For complete documentation and examples of the Proxy library, please visit the upstream repository:
- **Upstream Repository**: [microsoft/proxy](https://github.com/microsoft/proxy)
- **Documentation**: [microsoft.github.io/proxy](https://microsoft.github.io/proxy/)
- **Specification**: [Proxy Specification](https://microsoft.github.io/proxy/spec)

## License

This configuration example follows the same license as the upstream Proxy library.

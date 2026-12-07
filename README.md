# W++ Compiler (v1.0.0)

A lightweight, cross-platform transpiler and compiler for the **W++** (`.wpp`) programming language, written in C++. It translates W++ source code into intermediate C++ and compiles it to native executables using `cl.exe` (Windows) or `g++` (Linux).

## Key Features (v1.0.0)
- **Pipeline:** Complete `Lexer` → `Parser (AST)` → `CodeGenerator` architecture.
- **Diagnostics:** Scope-aware semantic analysis with `SymbolTable` for tracking declarations and reporting errors.
- **Language Support:** User-defined `structs`, range-based `foreach` loops, control flow statements (`else if`, `break`, `continue`), enhanced I/O, explicit type casting, and container helpers.
- **CLI Flags:** Support for `-o`, `--run`, `--emit-cpp`, `--version`, `--help`, automatic cleanup, and default optimization flags (`/O2` / `-O2`).

## Syntax Reference & Examples
The repository includes a comprehensive syntax mapping table comparing W++ constructs (such as `output`, `input`, standard data types, structs, and module imports) to their C++ equivalents, along with sample scripts in the `examples/` directory.

## Prerequisites & Building
- **Windows:** Visual Studio with C++ desktop development tools (`cl.exe`).
- **Linux:** `g++` with C++17 support:
  ```bash
  g++ -O2 -std=c++17 main.cpp -o wpp
  ```

## Usage
```bash
wpp <input.wpp> [-o <output>] [--run] [--emit-cpp] [--version] [--help]
```
- `-o <output>`: Specify custom binary output name.
- `--run`: Automatically execute the compiled binary.
- `--emit-cpp`: Keep the generated intermediate C++ file (`out.cpp`).

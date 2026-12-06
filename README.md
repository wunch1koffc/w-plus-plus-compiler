# W++ Compiler (`v0.1.0` — Pre-release)

> **Status:** Pre-release `0.1.0` — Added functions, vectors, pointers, UTF-8 console support, and standard module imports.

A lightweight, cross-platform transpiler (compiler) for the **W++** (`.wpp`) programming language, written in C++.

The compiler reads W++ source files, performs lexical analysis, generates an intermediate C++ source file (`out.cpp`), and automatically compiles it into a native executable using the system's C++ compiler (`cl.exe` on Windows or `g++` on Linux).

---

## Changelog

### `0.1.0` (Pre-release)
* **I/O & UTF-8:** Added `input(...)`, `print(...)` (without newline), `getline(...)`, and automatic UTF-8 console setup (`CP65001`) on Windows.
* **Data Types & Memory:** Added `float32`, `float64`, `string`, `bool`, `char`, pointers (`*`, `&`), `null`, and `addr(...)` helper.
* **Functions & Modules:** Added custom function declarations (`func`) and module imports (`add math`, `add vector`, `add map`, `add time`, `add random`).
* **Collections & Built-ins:** Added `vector`, `map`, `pair`, `len(...)`, `push(...)`, and `sleep(...)`.
* **Operators:** Added comparison and logical operators (`==`, `!=`, `<=`, `>=`, `and`, `or`, `not`, `++`, `--`, `+=`, `-=`).

### `0.0.1` (Pre-release)
* Initial release with `output(...)`, `int32`/`int64`, `success`/`failure`, and basic C++ transpilation pipeline.

---

## Language Features & Syntax

| W++ Construct | C++ Equivalent | Description |
| :--- | :--- | :--- |
| `output(...)` | `std::cout << ... << "\n"` | Prints text or expressions with a newline |
| `print(...)` | `std::cout << ...` | Prints text or expressions without a newline |
| `input(x)` | `std::cin >> x` | Reads a value from standard input |
| `getline(s)` | `std::getline(std::cin, s)` | Reads a full line including spaces |
| `int32` / `int64` | `int` / `long long` | 32-bit and 64-bit signed integers |
| `float32` / `float64` | `float` / `double` | 32-bit and 64-bit floating-point numbers |
| `string` / `bool` | `std::string` / `bool` | Text strings and boolean values |
| `func` | *(C++ function)* | Declares a custom function outside `main` |
| `add <module>` | `#include <...>` | Imports standard modules (`math`, `vector`, `map`, `time`, `random`) |
| `vector<T>` / `map<K, V>` | `std::vector<T>` / `std::unordered_map<K, V>` | Dynamic arrays and hash maps |
| `len(x)` / `push(v, val)` | `x.size()` / `v.push_back(val)` | Built-in helpers for containers and strings |
| `addr(x)` / `null` | `(void*)&x` / `nullptr` | Memory address helper and null pointer |
| `sleep(ms)` | `std::this_thread::sleep_for(...)` | Pauses execution for `ms` milliseconds |
| `success` / `failure` | `0` / `1` | Program exit codes |

---

## Examples

Ready-to-run `.wpp` programs are located in the [`examples/`](./examples) directory:

* [`hello_world.wpp`](./examples/hello_world.wpp) — Basic console output and UTF-8 support.
* [`calculator.wpp`](./examples/calculator.wpp) — User input, floating-point math, and `if`/`else` conditions.
* [`functions_and_vectors.wpp`](./examples/functions_and_vectors.wpp) — Custom `func` declarations and `vector` operations (`push`, `len`).
* [`pointers.wpp`](./examples/pointers.wpp) — Working with pointers (`*`, `&`) and printing memory addresses via `addr(...)`.
* [`interactive_timer.wpp`](./examples/interactive_timer.wpp) — Reading full lines with `getline` and using `sleep` from the `time` module.

---

## Prerequisites

* **Windows:** Visual Studio with the *Desktop development with C++* workload installed (for `cl.exe` access).
* **Linux:** `g++` compiler installed.

---

## Building the Compiler

### Windows (Visual Studio)
1. Open the solution in Visual Studio.
2. Press `Ctrl + Shift + B` (or go to **Build → Build Solution**).
3. Rename or copy the compiled binary as `wpp.exe`.

### Linux (Terminal)
```bash
g++ -O2 main.cpp -o wpp
```

---

## Usage

Run the compiler executable and pass the path to a `.wpp` source file as a command-line argument.

### Windows
> **Note:** Run the command from the **Developer Command Prompt for VS** (or ensure `cl.exe` is added to your system `PATH`).

```cmd
wpp.exe examples\hello_world.wpp
program.exe
```

### Linux
```bash
./wpp examples/hello_world.wpp
./program
```

---

## How It Works

1. **File Reader:** Reads the `.wpp` file using low-level OS system calls (`_open` on Windows, `open` on Linux), normalizes line endings (`\r`), and strips `UTF-8 BOM` headers if present.
2. **Lexer:** Tokenizes the source code into string literals, multi-character operators (`==`, `!=`, `<=`, `>=`, `&&`, `||`, etc.), keywords, identifiers, and punctuation.
3. **Code Generator:** Uses a hash table (`std::unordered_map`) and state tracking to translate W++ constructs into valid C++ code (`headers`, `functions`, and `main` body) and writes it to `out.cpp`.
4. **Native Compilation:** Invokes the platform-specific compiler (`cl.exe` with `/utf-8` on Windows or `g++` on Linux) to build the final executable (`program.exe` or `program`).

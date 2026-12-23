# mypreprocessor — Custom C Preprocessor

A modular C preprocessor built in C on Ubuntu with `gcc` that performs comment removal, header file inclusion, and macro substitution, outputting an extended `.i` source file.

## Features

- **Comment Removal (`comment_removal.c`)**
  - Removes single-line (`//`) comments, including line-spliced (`\`) continuations.
  - Removes multi-line (`/* ... */`) comments while preserving line structure.
  - Emits a single space for inline block comments to prevent token merging (e.g., `int/*c*/x;` becomes `int x;`).
  - Preserves comment-like sequences inside string (`"..."`) and character (`'...'`) literals, including escaped backslashes and quotes.
  - Prints a warning to `stderr` for unterminated block comments.
- **File Inclusion (`header_inclusion.c`)**
  - Expands `#include "filename"` from the current working directory and `#include <filename>` from GCC and standard Ubuntu system include paths.
  - Caches the GCC include directory once per run.
  - Supports nested includes with circular-include tracking and a recursion-depth limit (`MAX_RECURSION_DEPTH 100`).
  - Appends a trailing newline after each included file to prevent line merging.
- **Macro Substitution (`macro_handler.c`)**
  - Removes handled `#define` directives from the generated `.i` output while passing other directives through unchanged.
  - Supports object-like macros (`#define PI 3.14`), zero-argument macros (`#define ZERO() 7`), single-argument macros (`#define SQUARE(x) ((x) * (x))`), and multi-argument macros (`#define ADD(a, b) ((a) + (b))`).
  - Supports nested/recursive macro expansion with a depth guard (`MAX_EXPAND_DEPTH 20`).
  - Preserves string and character literals inside macro bodies and argument lists.

## Project Structure

```text
.
├── header.h             # Shared declarations and include guards
├── main.c               # CLI parsing and 3-stage preprocessing pipeline
├── comment_removal.c    # Stage 1: single-line and multi-line comment removal
├── header_inclusion.c   # Stage 2: #include expansion with loop protection
├── macro_handler.c      # Stage 3: #define storage and macro substitution
├── Makefile             # Build script compiling all modules into mypreprocessor
└── README.md            # Project documentation
```

## Build & Usage

### Prerequisites
- Ubuntu / Linux
- `gcc` and `make`

### Compile
```bash
make
```

### Run
```bash
./mypreprocessor inputfile.c
```
This generates `inputfile.i` in the same directory as the input file.

### Clean Build Artifacts
```bash
make clean
```

## Testing

The preprocessor was tested on Ubuntu with `gcc` (`-Wall -Wextra`) and compared against `gcc -E -P` using `diff -u -B -w`:

- Comment removal (inline, multi-line, line-spliced, and string/character literals): matched `gcc -E -P` and executed cleanly.
- Simple, zero-argument, multi-argument, nested, and quote-protected macros: matched `gcc -E -P` and executed cleanly.
- Nested local `#include "..."` headers with comments and macros: matched `gcc -E -P` and executed cleanly.
- Macro redefinition, identifier boundaries, uncalled function-like macro names, and quoted commas/parentheses: matched `gcc -E -P` and executed cleanly.

## Known Limitations

- Conditional compilation directives (`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`), multi-line `#define` continuations (`\`), token pasting (`##`), stringizing (`#`), and variadic macros (`__VA_ARGS__`) are not implemented. As a result, `.i` output generated from full system headers like `<stdio.h>` contains unexpanded glibc directives and cannot be compiled directly with `gcc`.
- `#include "..."` resolves relative to the current working directory.


## Author

- **Name:** Karthik K Rao
- **Vector ID:** V26BE3K8

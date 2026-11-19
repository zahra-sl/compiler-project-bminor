# B-Minor Compiler 

This repository contains Phase 1 of the Compiler Design course project. In this phase a lexical analyzer and a syntax analyzer for the B-Minor language are written in C++. The parser builds an abstract syntax tree (AST), and the syntax highlighter uses this tree to color the source code in the terminal with ANSI codes or in an HTML page.

## Requirements

Building the project needs a C++ compiler with C++17 support and CMake 3.16 or newer. Ninja is optional and only makes the build faster. The project does not depend on any external library and only uses the C++ standard library. The current version is built and tested with g++ 16 in the MSYS2 UCRT64 environment on Windows.

## Building

Run these commands in the root folder of the project.

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

If Ninja is not installed, remove `-G Ninja` so that CMake picks the default build tool of the system. After the build, two programs are created in the `build` folder. `bminor` is the tool itself and `bminor_tests` runs the unit tests. On Windows they also get the `.exe` extension.

If you use Visual Studio, run the second command like this and find the programs in `build\Release`.

```bash
cmake --build build --config Release
```

## Running

The general form of running the program is:

```bash
bminor [option] <source-file> [-o <output-file>]
```

| Option | What it does |
|---|---|
| `--ansi` | Shows the code with ANSI colors in the terminal. This is the default when no option is given |
| `--html` | Writes a standalone HTML page with embedded CSS that contains the highlighted code |
| `--tokens` | Prints every token with its file name, line and column |
| `--ast` | Prints the abstract syntax tree of the program |
| `--check` | Only reports lexical and syntax errors |
| `--classify` | Shows the highlighting category of each token, as decided from the AST |
| `-o`, `--output` | Writes the result to the given file instead of the terminal |
| `-h`, `--help` | Shows the help text |

Some examples:

```bash
./build/bminor examples/valid/factorial.bminor
./build/bminor --html examples/valid/factorial.bminor -o factorial.html
./build/bminor --tokens examples/valid/hello.bminor
./build/bminor --ast examples/valid/factorial.bminor
./build/bminor --check examples/invalid/syntax_errors.bminor
```

Error messages are always printed to standard error. Each message has the file name, line, column and kind of error, and below it the related source line is shown with a `^` under the error position. The program does not stop at the first error and reports all errors of the file in one run.

The exit code shows the result of the run. If the file has no lexical or syntax errors the exit code is 0. If the file has errors the exit code is 1. If the file cannot be opened or a wrong option is given the exit code is 2.

## Running the tests

After building the project, all tests are run with this command:

```bash
ctest --test-dir build --output-on-failure
```

The `--test-dir` option exists in CMake 3.20 and later. With older versions, go to the `build` folder and run:

```bash
ctest --output-on-failure
```

This runs two kinds of tests. The first kind are unit tests that check each part of the project separately. The second kind runs the real `bminor` program on every file in the `examples` folder with all options and checks the exit code. The expected errors of each invalid program are written in a file with the `.expected` extension next to it, and a unit test compares the real errors with that file exactly.

To run only the unit tests, or only some of them, run the test program directly. A word after the program name runs only the tests whose name contains that word.

```bash
./build/bminor_tests
./build/bminor_tests recovery
```

## Sample outputs

The `samples` folder has some ready outputs made from the programs in the `examples` folder: HTML pages, the ANSI output, the token list and the AST of the factorial program. To build these files again, run:

```bash
cmake --build build --target samples
```

You can view the ANSI file in a terminal with `cat`, or `type` on Windows, to see the colors.

## Project structure

| Path | Contents |
|---|---|
| `src/common` | Source file handling, source locations and collecting error messages |
| `src/lexer` | Token definitions and the lexical analyzer |
| `src/ast` | AST node classes, the visitor and the tree printer |
| `src/parser` | Recursive descent parser and error recovery |
| `src/frontend` | Runs the lexer and the parser one after the other |
| `src/highlight` | AST based token classification and the ANSI and HTML output |
| `src/cli` | Reading command line options and running the commands |
| `tests` | Unit tests and the command line test script |
| `examples/valid` | Correct B-Minor programs |
| `examples/invalid` | Programs with errors, together with their expected errors |
| `samples` | Generated sample outputs |
| `docs` | Grammar and project report |

## Documentation

The complete grammar of the language in EBNF notation is in `docs/grammar.ebnf`. The full project report is a Word document in the `docs` folder. It covers the architecture, the formal definition of every token with regular expressions, the longest match and keyword priority rules, the grammar analysis with left recursion removal and FIRST and FOLLOW sets, the AST design, error recovery, syntax highlighting and the test results.

## Language decisions

The word `while` is in the B-Minor keyword list, but the language has no while statement. So the word is reserved, and if it is used as a loop a syntax error is reported that suggests writing the same loop with `for`.

The minus sign is not part of an integer literal. The parser reads it as a unary operator. If the sign were part of the number, an expression like `n-1` would be read as the two tokens `n` and `-1` and would not work.

Operator precedence follows C, and the `^` operator for power is right associative. Following the table in the course slides, unary operators bind tighter than power, so `-2^2` means `(-2)^2`.

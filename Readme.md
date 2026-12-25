# RAM CODE

RAM CODE is a small experimental programming language and compiler written in C++. I started it as a fun project after watching a Ramayana movie, borrowing a few Sanskrit-inspired terms for the language. It is also a way to learn how programming languages work and to get hands-on practice with problem solving and data structures.

I have taken this project through function definitions, calls, and returned values, and I am taking a break at this milestone. It is not a finished language, but I may return to extend it later.

It may be a small language, but it let me build a complete path from source text to native machine instructions. The interesting part for me was understanding each step and making the pieces work together.

## Current idea

The language uses familiar programming concepts with its own keywords:

| Keyword | Meaning |
| --- | --- |
| `patra` | Declare a variable |
| `pushpak` | Exit the program, optionally with a value |
| `karya` | Define a function |
| `ret` | Return a value from a function |

For example, the current basic syntax looks like this:

```text
patra x = 5
patra result = x + 3 * 2
pushpak(result)
```

Expressions support integer literals, identifiers, parentheses, and `+`, `-`, `*`, and `/`. Multiplication and division have higher precedence than addition and subtraction. Four spaces are used for indentation when the lexer sees nested blocks.

Functions can be defined with named parameters and called in expressions. Arguments are whitespace-separated, matching the current function-definition syntax:

```text
karya add(a b) :
    ret a + b

add(2 3)
patra total = add(4 5) * 2
```

Function return values are passed back in `rax` and can be used in expressions or assignments.

## How it works

The compiler follows a small, direct pipeline:

1. **Lexer** (`src/lexer.hpp`) scans source text and creates tokens, tracking line numbers and indentation changes.
2. **Parser** (`src/parser.hpp`) consumes those tokens and builds an abstract syntax tree. Expressions are parsed with precedence, and AST node kinds are represented with `std::variant`.
3. **Assembly generator** (`src/genasm.hpp`) walks the tree and emits x86-64 assembly for Linux. It uses the machine stack for intermediate expression values and tracks variables by name and stack position.
4. **Driver** (`src/main.cpp`) reads a source file, prints the tokens, writes `output.asm`, then invokes NASM and the linker to produce an executable.

The parser uses a simple arena allocator (`src/arena-allocator.hpp`) for AST nodes. This was a chance to explore allocation and lifetime management alongside the compiler itself.

## How to continue the project

When RAM CODE reads a program, each stage turns it into a more structured form:

```text
source text -> tokens -> syntax tree -> assembly -> object file -> executable
```

The **lexer** reads characters and groups them into tokens such as `patra`, identifiers, numbers, and operators. It also records line numbers and turns indentation changes into scope tokens. The **parser** checks whether those tokens follow the language's rules and builds AST nodes to describe the program. The **assembly generator** walks those nodes and writes the corresponding x86-64 instructions. NASM and `ld`, invoked by the driver, turn that assembly into an executable.

For a new keyword or language feature, a useful workflow is:

1. Decide the syntax and meaning first. Write a small example of how the feature should look, and add its rule to `docs/grammer.md`.
2. Add a token kind in `TokenType` in `src/lexer.hpp`, give it a readable name in `tokenTypeToString`, and teach `Lexer::tokenize()` to recognize the keyword. For a keyword, only match the complete identifier; otherwise a longer name beginning with the keyword could be misread.
3. Update the parser in `src/parser.hpp`. Add or adjust AST node types to represent the new construct, then teach `parse_stmt()` or `parse_expr()` how to build those nodes. For operators, also define their precedence in `bin_prec()`.
4. Add handling for the new AST node in `src/genasm.hpp`, so the feature has behavior in the generated program. A keyword that is tokenized and parsed but has no code generation is not implemented end to end.
5. Add a small `.ram` example and check each stage: inspect the printed tokens, confirm the parser accepts the intended syntax (and rejects malformed syntax), then inspect and run the generated output where supported. Update the README's feature list if the feature is usable.

It is usually easier to add one small feature at a time and follow it through every stage. Function definitions, calls, and returned values now have parser and assembly support.

## Build and try it

The project uses CMake and C++20. NASM and the GNU linker (`ld`) are also needed by the current driver.

```sh
cmake -S . -B build
cmake --build build
./build/ram path/to/program.ram
```

Running the compiler writes `output.asm`, `output.o`, and `output` in the current working directory. The driver also prints the tokens it recognized.

## Completed milestone: functions

The current implementation supports function definitions with named parameters, function calls as statements or expressions, and returning expression values. The compiler passes arguments on the stack, generates function bodies, and makes return values available to the caller.

Along the way, I built the main pieces of a small compiler:

- A lexer that recognizes keywords, names, numbers, operators, and indentation changes.
- A parser that handles statements, function definitions and calls, and arithmetic expressions with precedence and parentheses.
- An AST made from distinct node types, with `std::variant` used to represent alternative forms.
- Assembly generation for integer expressions, variables, function definitions and calls, return values, and program exit on x86-64 Linux.
- A driver that connects the stages and calls NASM and `ld` to assemble and link the generated code.
- An arena allocator used to keep the parser's AST nodes together.

That means the project has moved beyond a language idea: it has a compiler pipeline and a path from its implemented language subset to a native executable.

## What I learned

Building RAM CODE gave me practice breaking a larger problem into stages: scanning characters, defining tokens, parsing expressions, representing syntax as data, and translating that representation into machine instructions. It also gave me substantial practice reasoning about data structures, especially AST variants, vectors, stack locations, and the arena allocator.

The project began as a fun response to a Ramayana movie. Names like `pushpak`, `patra`, and `karya` give the language its own character, while the compiler work gave me a practical way to explore how programming languages operate under the surface.

This is an exploration project rather than a finished language. The language still needs broader control flow, type rules, and stronger scope handling. There is plenty left to learn and build if I continue the project.

## Project notes

- [Detailed project documentation](documentations.md) explains the code structure, compiler stages, AST, allocator, assembly generation, and ways to extend the language.
- `docs/grammer.md` describes the current supported grammar.
- `docs/possible_Operations.md` records operation ideas.

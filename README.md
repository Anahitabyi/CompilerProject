# MiniC Compiler Project — Phase 1

## 1. Project Overview

This project implements the front end of a MiniC compiler using C++17 as part of the Compiler Design course.

The compiler performs:

- Lexical analysis (Scanner)
- Syntax analysis (Parser)
- Abstract Syntax Tree (AST) construction
- Symbol table management
- Semantic analysis and type checking
- Annotated AST generation
- Error detection and reporting

The front end validates MiniC source programs and produces an annotated AST and a symbol table after successful analysis.

## 2. Compiler Architecture

The compilation pipeline is organized as follows:

```text
MiniC Source Code
        |
        v
Lexical Analysis (Scanner)
        |
        v
    Token Stream
        |
        v
Syntax Analysis (Parser)
        |
        v
Abstract Syntax Tree (AST)
        |
        v
Semantic Analysis <--> Symbol Table
        |
        v
Annotated AST
```

Each component has a separate responsibility and communicates with the next stage through defined interfaces.

The scanner converts source code into tokens. The parser consumes these tokens and constructs an AST. The semantic analyzer traverses the AST, resolves identifiers, checks types, and annotates expressions with their types.

## 3. MiniC Language Features

The implemented language supports:

- Integer and boolean data types
- Variable and constant declarations
- The `final` keyword
- Global and local variables
- Nested scopes and variable shadowing
- Arrays and array initialization
- Arithmetic operators
- Relational and logical operators
- Assignment statements
- Increment and decrement operators
- `if` and `else` statements
- `while` and `for` loops
- `break` and `continue` statements
- Function declarations and calls
- Function parameters and return values
- Recursive functions
- Print statements

The grammar and language design decisions are documented in:

- [Reference Grammar](docs/Grammar_V10.ebnf)
- [Parser Grammar](docs/Grammar_Parser_V10.ebnf)
- [Grammar Design Decisions](docs/grammar_decisions.md)

## 4. Project Structure

```text
CompilerProject/
|
|-- include/minic/
|   |-- scanner.hpp
|   |-- parser.hpp
|   |-- ast.hpp
|   |-- symbol.hpp
|   `-- semantic.hpp
|
|-- src/
|   |-- scanner.cpp
|   |-- parser.cpp
|   |-- ast_dump.cpp
|   |-- symbol.cpp
|   `-- semantic.cpp
|
|-- examples/
|   |-- scanner_demo.cpp
|   |-- integration_demo.cpp
|   `-- semantic_demo.cpp
|
|-- tests/
|   |-- scanner_tests.cpp
|   |-- parser_tests.cpp
|   |-- ast_tests.cpp
|   |-- symbol_tests.cpp
|   |-- semantic_tests.cpp
|   |-- integration/
|   `-- semantic/
|
|-- tools/
|   |-- first_follow.cpp
|   `-- parsing_table.cpp
|
|-- docs/
`-- README.md
```

## 5. Build and Run

### Requirements

- A C++ compiler with C++17 support
- Git Bash or a compatible terminal

On Windows, MSYS2 UCRT64 can be used to provide the GNU C++ compiler.

If Git Bash cannot locate an existing MSYS2 installation at its default location, run:

```bash
export PATH="/c/msys64/ucrt64/bin:$PATH"
```

Verify that the compiler is available:

```bash
g++ --version
```

### Build the complete front end

Run the following command from the project root:

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp src/parser.cpp src/ast_dump.cpp src/symbol.cpp src/semantic.cpp examples/semantic_demo.cpp -o semantic_demo.exe
```

### Run a valid MiniC program

```bash
./semantic_demo.exe tests/semantic/valid_all.mc
```

Expected output:

```text
Semantic analysis OK
```

### Display the annotated AST

```bash
./semantic_demo.exe tests/semantic/valid_all.mc --ast
```

### Display the symbol table

```bash
./semantic_demo.exe tests/semantic/valid_all.mc --symbols
```

### Display both outputs

```bash
./semantic_demo.exe tests/semantic/valid_all.mc --ast --symbols
```

The annotated AST and symbol table are displayed after successful semantic analysis.

### Run an invalid program

```bash
./semantic_demo.exe tests/semantic/err_types.mc
```

Output:

```text
Semantic error at 4:15: operator '+' requires 'int' operands, got 'int' and 'bool'
Semantic error at 5:14: cannot assign 'int' to 'bool'
Semantic error at 6:9: condition of 'if' must be 'bool', got 'int'
```

## 6. Lexical Analysis

The scanner reads MiniC source code and converts it into a sequence of tokens.

Each token contains the following information:

- Token category
- Original lexeme
- Line number
- Column number

The scanner recognizes keywords, identifiers, literals, operators, and delimiters. It also handles whitespace and comments.

The demos collect lexical errors with their line and column and report them in source order.

### Build and run the scanner independently

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp examples/scanner_demo.cpp -o scanner_demo.exe
./scanner_demo.exe --file tests/integration/demo_valid.mc
```

### Run scanner unit tests

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp tests/scanner_tests.cpp -o scanner_tests.exe
./scanner_tests.exe
```

The complete token specification, scanner contract, and sample outputs are available in:

- [Scanner Documentation](docs/scanner_tokens.md)

## 7. Syntax Analysis

See the [Parser, Grammar, and AST Report](docs/report_parser_ast.md) for the parsing strategy, grammar decisions, AST structure, and test coverage.

The parser receives the token sequence generated by the scanner and checks whether it conforms to the MiniC grammar.

During parsing, the compiler constructs an Abstract Syntax Tree representing the structure of the source program.

The parser supports operator precedence, associativity, nested statements, function declarations, and control-flow constructs.

For example, the expression:

```c
a + b * 2
```

is represented structurally as:

```text
(+ a (* b 2))
```

This representation preserves the higher precedence of multiplication.

The parser also implements error recovery and attempts to continue parsing after encountering syntax errors.

Detailed documentation:

- [Parser Grammar](docs/Grammar_Parser_V10.ebnf)
- [Grammar Decisions](docs/grammar_decisions.md)
- [Parser and AST Decisions](docs/parser_ast_decisions.md)

## 8. FIRST and FOLLOW Sets and Predictive Parsing Table

FIRST and FOLLOW sets were calculated for the MiniC v10 grammar.

The calculated sets are used to analyze production selection and construct the predictive parsing table.

### Worked Example

`ForPostOpt` expands to `ForPost` or `eps`.

`ForPost` starts with `IDENT`, `INC`, or `DEC`.

Therefore:

```text
FIRST(ForPostOpt) = { IDENT, INC, DEC, eps }
FOLLOW(ForPostOpt) = { RPAREN }
```

When the lookahead token is `RPAREN`, the empty production is selected.

### Dangling Else

The predictive parsing table records both choices for `ElseOpt` on `KW_ELSE`.

Rule P1 selects the production containing `KW_ELSE Statement`, attaching the `else` statement to the nearest unmatched `if`.

### Grammar Analysis Documentation

- [Parser FIRST and FOLLOW Sets](docs/grammar_first_follow_bnf.md)
- [Reference FIRST and FOLLOW Sets](docs/grammar_first_follow_ebnf.md)
- [Predictive Parsing Table](docs/parsing_table_v10.md)

The v4 parsing table is retained as a historical development artifact.

### Reproducing the Original Grammar Analysis

The original v10 grammar analysis was generated from commit `794186c`.

The following commands reproduce those historical reports:

```bash
(
    set -e
    tmp=$(mktemp -d)

    git show 794186c:Grammar-V10.ebnf > "$tmp/Grammar-V10.ebnf"
    git show 794186c:Grammer-Parser-V10.bnf > "$tmp/Grammer-Parser-V10.bnf"

    g++ -std=c++17 tools/first_follow.cpp -o "$tmp/sets.exe"
    g++ -std=c++17 tools/parsing_table.cpp -o "$tmp/table.exe"

    "$tmp/sets.exe" "$tmp/Grammar-V10.ebnf" docs/grammar_first_follow_ebnf.md 794186c
    "$tmp/sets.exe" "$tmp/Grammer-Parser-V10.bnf" docs/grammar_first_follow_bnf.md 794186c
    "$tmp/table.exe" "$tmp/Grammer-Parser-V10.bnf" docs/grammar_first_follow_bnf.md docs/parsing_table_v10.md
)
```

These tools automate the computation of the grammar sets and predictive parsing table.

## 9. Abstract Syntax Tree (AST)

The AST represents the hierarchical structure of a MiniC program.

The AST contains nodes representing:

- Programs and functions
- Variable and constant declarations
- Blocks and statements
- Conditional and loop statements
- Function calls and returns
- Array access and initialization
- Unary and binary expressions
- Identifiers and literals

The tree is constructed during syntax analysis and subsequently traversed during semantic analysis.

The AST node definitions and interfaces are documented in:

- [AST Contract](docs/ast_contract.md)
- [Parser and AST Decisions](docs/parser_ast_decisions.md)

## 10. Symbol Table

The symbol table stores information about declared identifiers and supports name resolution during semantic analysis.

Stored information includes:

- Identifier name
- Symbol kind
- Data type
- Scope depth
- Declaration location
- Function parameter types
- Array size
- Initializer information, when available

Nested scopes allow local declarations to shadow declarations from outer scopes.

The following is an excerpt from the symbol table generated for `valid_all.mc`:

```text
scope  kind       type   name      at       details
0      variable   int    g         2:1      init=10
0      constant   int    LIMIT     3:1      init=5
0      function   int    fact      5:1      params(int)
1      parameter  int    n         5:10
0      function   bool   isEven    12:1     params(int)
1      parameter  int    n         12:13
0      function   void   main      16:1     params()
1      variable   int    a         17:5     array[3] init-list(3)
1      variable   int    sum       18:5     init=0
2      variable   int    i         19:10    init=0
1      variable   bool   ok        28:5     init=<expr>
```

## 11. Semantic Analysis

Semantic analysis traverses the AST and validates the meaning of the source program according to the MiniC language rules.

The implemented checks include:

| Semantic Check | Description |
|---|---|
| Declaration checking | Detects invalid redeclarations |
| Name resolution | Detects undeclared identifiers |
| Scope checking | Resolves identifiers in nested scopes |
| Type checking | Validates expression operand types |
| Assignment checking | Ensures compatible assignment types |
| Constant checking | Prevents assignment to final constants |
| Condition checking | Requires boolean conditions |
| Function call checking | Validates arguments and parameter types |
| Return checking | Checks compatibility with function return types |
| Array checking | Validates array usage and index types |
| Loop statement checking | Validates the placement of break and continue |

Further information is available in:

- [Semantic Analysis Documentation](docs/semantic_analysis.md)
- [Semantic Component README](docs/semantic_README.md)

## 12. Annotated AST

After successful semantic analysis, expression nodes contain type annotations and, where applicable, references to the corresponding symbol declarations.

For example, the following expression appears in the annotated AST of the factorial program:

```text
(<= n:int@5:10 1:int):bool
```

This indicates that:

- `n` has type `int`.
- The declaration of `n` is located at line 5, column 10.
- The literal `1` has type `int`.
- The comparison produces a value of type `bool`.

Another important example is variable shadowing.

In TA test 24, the identifier `x` is resolved to a boolean declaration inside a nested block and to an integer declaration after leaving that block.

The resulting type annotations demonstrate that the semantic analyzer resolves identifiers according to their scopes.

## 13. Error Handling

The compiler distinguishes three categories of errors:

| Error Category | Detection Stage | Examples |
|---|---|---|
| Lexical Error | Scanner | Invalid characters and unclosed comments |
| Syntax Error | Parser | Missing delimiters and invalid statement structure |
| Semantic Error | Semantic Analyzer | Undeclared identifiers and incompatible types |

The scanner skips invalid characters and resumes on the next line after an unterminated string. An unclosed block comment consumes the rest of the file. Parsing starts only if scanning succeeds.

The parser attempts to recover from syntax errors and report additional errors when possible.

Semantic analysis is performed after successful parsing and can report multiple semantic errors.

Diagnostics include source locations and descriptive messages.

## 14. Design Decisions

Several language and implementation decisions were made during the development of the compiler.

These include:

- Attaching an else clause to the nearest unmatched if statement.
- Supporting prefix and postfix increment and decrement operations.
- Supporting nested scopes and variable shadowing.
- Allowing string literals as direct print arguments.
- Using type annotations in the AST to represent the results of semantic analysis.
- Representing declaration information through a scoped symbol table.

Detailed design decisions and their implementation are described in:

- [Grammar Design Decisions](docs/grammar_decisions.md)
- [Parser and AST Decisions](docs/parser_ast_decisions.md)
- [Semantic Analysis Documentation](docs/semantic_analysis.md)

## 15. Testing and Results

The project includes independent component tests and end-to-end integration tests.

### Symbol Table Tests

```bash
g++ -std=c++17 -Iinclude src/symbol.cpp tests/symbol_tests.cpp -o symbol_tests.exe
./symbol_tests.exe
```

### Semantic Analysis Tests

```bash
g++ -std=c++17 -Iinclude src/symbol.cpp src/semantic.cpp tests/semantic_tests.cpp -o semantic_tests.exe
./semantic_tests.exe
```

### Sample MiniC Programs

| Test Program | Purpose |
|---|---|
| [demo_valid.mc](tests/integration/demo_valid.mc) | Basic valid program |
| [array_valid.mc](tests/integration/array_valid.mc) | Array declarations and operations |
| [function_valid.mc](tests/integration/function_valid.mc) | Function declarations and calls |
| [loops_v10.mc](tests/integration/loops_v10.mc) | Loops and conditional statements |
| [valid_all.mc](tests/semantic/valid_all.mc) | Recursion, arrays, functions and boolean expressions |
| [bad_character.mc](tests/integration/bad_character.mc) | Lexical error |
| [unclosed_comment.mc](tests/integration/unclosed_comment.mc) | Unclosed comment |
| [array_missing_bracket.mc](tests/integration/array_missing_bracket.mc) | Syntax error |
| [err_types.mc](tests/semantic/err_types.mc) | Multiple type errors |
| [err_final_array.mc](tests/semantic/err_final_array.mc) | Constant and array errors |
| [err_call_return.mc](tests/semantic/err_call_return.mc) | Function call and return errors |
| [err_scope_loop.mc](tests/semantic/err_scope_loop.mc) | Scope and loop-related errors |

### TA Test Suite Results

The integrated compiler was evaluated using all 28 test cases provided by the teaching assistant on commit `ac81efc`.

| Expected Result | Test Numbers | Passed |
|---|---|---:|
| Valid programs | 1–7, 14, 24 | 9/9 |
| Lexical errors | 12 | 1/1 |
| Syntax errors | 8–11, 13 | 5/5 |
| Semantic errors | 15–23, 25–28 | 13/13 |
| **Total** | **1–28** | **28/28** |

All nine valid programs were accepted. All nineteen invalid programs were rejected at their expected analysis stage.

Additional test results are available in:

- [Integration Checks](docs/day9_checks.md)
- [Semantic Test Results](docs/semantic_results.md)

## 16. Team Contributions

| Team Member | Responsibilities |
|---|---|
| Anahita | Lexical analysis, token specification, FIRST and FOLLOW computation, predictive parsing table, integration and testing |
| Shima | Grammar design, syntax analysis, parser implementation and AST construction |
| Sara | Symbol table, scope management, semantic analysis and type checking |

## 17. Conclusion

Phase 1 implements the integrated front end of the MiniC compiler, including lexical analysis, syntax analysis, AST construction, symbol table management, semantic analysis, and type annotation.

The modular architecture allows individual components to be tested independently and provides a foundation for subsequent compiler phases.
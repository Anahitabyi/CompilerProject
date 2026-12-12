# MiniC scanner contract

Include `minic/scanner.hpp` and link `src/scanner.cpp`. Call `minic::scan(source)` to get the token stream. Each token has a category, lexeme, line, and column. Positions start at 1, tabs count as one column, and `EOF` has an empty lexeme.

Identifiers use ASCII letters or underscores, followed by ASCII letters, underscores, or digits. Keywords are case sensitive. Integer literals are sequences of digits.

The scanner skips `//` line comments and `/* ... */` block comments while tracking positions. String literals are enclosed in double quotes on a single line. The lexeme includes both quotes. Backslashes are ordinary characters. An unterminated string or block comment raises an error at its opening position.

| Lexeme or pattern | Token category |
|---|---|
| `int` | `KW_INT` |
| `bool` | `KW_BOOL` |
| `void` | `KW_VOID` |
| `final` | `KW_FINAL` |
| `if` | `KW_IF` |
| `else` | `KW_ELSE` |
| `while` | `KW_WHILE` |
| `for` | `KW_FOR` |
| `return` | `KW_RETURN` |
| `print` | `KW_PRINT` |
| `true` | `KW_TRUE` |
| `false` | `KW_FALSE` |
| `and` | `KW_AND` |
| `or` | `KW_OR` |
| `not` | `KW_NOT` |
| `break` | `KW_BREAK` |
| `continue` | `KW_CONTINUE` |
| `=` | `ASSIGN` |
| `==` | `EQ` |
| `!=` | `NE` |
| `<` | `LT` |
| `<=` | `LE` |
| `>` | `GT` |
| `>=` | `GE` |
| `+` | `PLUS` |
| `-` | `MINUS` |
| `*` | `STAR` |
| `/` | `SLASH` |
| `%` | `PERCENT` |
| `++` | `INC` |
| `--` | `DEC` |
| `(` | `LPAREN` |
| `)` | `RPAREN` |
| `[` | `LBRACK` |
| `]` | `RBRACK` |
| `{` | `LBRACE` |
| `}` | `RBRACE` |
| `;` | `SEMICOLON` |
| `,` | `COMMA` |
| Identifier | `IDENT` |
| Integer | `INT_LITERAL` |
| Double-quoted text | `STRING_LITERAL` |
| End of input | `EOF` |

Build from the repository root in PowerShell:

```powershell
g++ -std=c++17 -Iinclude src/scanner.cpp examples/scanner_demo.cpp -o scanner_demo.exe
.\scanner_demo.exe "if ifx"
g++ -std=c++17 -Iinclude src/scanner.cpp tests/scanner_tests.cpp -o scanner_tests.exe
.\scanner_tests.exe
```
## Scanner file-mode results

Build and run from the repository root in Git Bash:

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp examples/scanner_demo.cpp -o scanner_demo.exe
./scanner_demo.exe --file tests/integration/demo_valid.mc
```

| Input file in `tests/integration/` | Observed scanner result |
|---|---|
| `demo_valid.mc` | Tokenized successfully through `EOF` at 5:1. |
| `demo_type_error.mc` | Tokenized successfully through `EOF` at 5:1. The type mismatch is checked during semantic analysis. |
| `bad_character.mc` | `Lexical error at 1:9: Invalid character '@'` |
| `unclosed_comment.mc` | `Lexical error at 1:12: Unterminated comment` |

## Lexical error recovery

Each LexicalError stores line, column and message separately.
Identifiers use ASCII letters, digits and underscores. Columns count bytes.
Outside strings and comments, a UTF-8 character may produce multiple errors.

The demos use `scanWithRecovery(source)` to collect tokens and lexical errors
in source order. The scanner skips invalid characters individually, resumes on
the next line after an unterminated string, and reaches end of file after an
unterminated block comment. Parsing starts only if the error list is empty.
The original `scan(source)` API still throws on the first lexical error.

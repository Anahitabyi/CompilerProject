# MiniC Compiler Project

The MiniC scanner reads source code and reports each token's category, text, line, and column.

## Build and run the scanner

Run these commands from the project root in Git Bash with a C++17 compiler:

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp examples/scanner_demo.cpp -o scanner_demo.exe
./scanner_demo.exe --file tests/integration/demo_valid.mc
```

## Run scanner tests

```bash
g++ -std=c++17 -Iinclude src/scanner.cpp tests/scanner_tests.cpp -o scanner_tests.exe
./scanner_tests.exe
```

See [the scanner contract and file-mode results](docs/scanner_tokens.md) for the token table and sample results.

## MiniC v10 grammar analysis

Source commit: `794186c` on Shima's branch.

- [Parser FIRST and FOLLOW](docs/grammar_first_follow_bnf.md)
- [Reference FIRST and FOLLOW](docs/grammar_first_follow_ebnf.md)
- [Predictive parsing table](docs/parsing_table_v10.md)
- [Integration checks](docs/day9_checks.md)

### Worked example

ForPostOpt expands to ForPost or eps. ForPost starts with IDENT, INC or DEC.
Thus FIRST(ForPostOpt) = { IDENT, INC, DEC, eps }.
RPAREN immediately follows ForPostOpt, so FOLLOW(ForPostOpt) = { RPAREN }.
On RPAREN, select eps. Prefix ++ and -- are intentional extensions.

The table records both choices for ElseOpt on KW_ELSE.
Rule P1 selects KW_ELSE Statement, attaching else to the nearest unmatched if.
See tests/integration/loops_v10.mc. The v4 table is historical.

### Reproduce the reports in Git Bash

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

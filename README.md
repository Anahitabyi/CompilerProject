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

`ForPostOpt` expands to `ForPost` or `eps`. `ForPost` starts with `IDENT`, `INC`, or `DEC`.
Thus `FIRST(ForPostOpt) = { IDENT, INC, DEC, eps }`.
`RPAREN` immediately follows `ForPostOpt`, so `FOLLOW(ForPostOpt) = { RPAREN }`.
On `RPAREN`, select `eps`. Prefix `++` and `--` are intentional extensions.

The table records both choices for `ElseOpt` on `KW_ELSE`.
Rule P1 selects `KW_ELSE Statement`, attaching `else` to the nearest unmatched `if`.
See [`loops_v10.mc`](tests/integration/loops_v10.mc). The v4 table is historical.

### Reproduce the reports in Git Bash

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

## Run the scanner + parser integration test

From the repository root in PowerShell, build the test driver with this
branch's scanner and the v10 parser from Shima's commit `794186c`.
The build files go in a temporary directory.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"

& {
    $dir = Join-Path $env:TEMP ("MiniC-check-" + [guid]::NewGuid().ToString("N"))
    $headers = Join-Path $dir 'include\minic'
    $zip = Join-Path $dir 'parser.zip'
    $exe = Join-Path $dir 'integration_demo.exe'

    New-Item -ItemType Directory -Path $headers -Force | Out-Null
    git archive --format=zip --output="$zip" 794186c ast.hpp parser.hpp parser.cpp ast_dump.cpp
    if ($LASTEXITCODE -ne 0) { throw 'Run git fetch origin, then try again.' }

    Expand-Archive -LiteralPath $zip -DestinationPath $dir
    Copy-Item -Path "$dir\ast.hpp","$dir\parser.hpp" -Destination $headers

    g++ -std=c++17 -Wall -Wextra -I include -I "$dir\include" `
        src/scanner.cpp "$dir\parser.cpp" "$dir\ast_dump.cpp" `
        examples/integration_demo.cpp -o "$exe"
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

    & $exe 'tests/integration/demo_valid.mc'
}
```

Expected AST:

```text
(Program (Func void demo (params) (Block (VarDecl int x (+ 2 3)) (Print x))))
```

This test runs the scanner and parser. The full pipeline, including
semantic analysis, was tested separately on Sara's commit `fe1f199`.
See [the integration checks](docs/day9_checks.md) for the other inputs
and their results.
For the semantic analysis and symbol table component, see [docs/semantic_README.md](docs/semantic_README.md).
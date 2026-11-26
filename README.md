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
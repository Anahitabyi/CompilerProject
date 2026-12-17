// End-to-end driver: .mc file -> Lexer -> Parser -> semantic analysis
// Usage:  semantic_demo.exe <file.mc> [--ast] [--symbols]
//   --ast      print the (typed) syntax tree after a successful analysis
//   --symbols  print the symbol table after a successful analysis
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include "minic/parser.hpp"
#include "minic/scanner.hpp"
#include "minic/semantic.hpp"
static const char* kindName(minic::SymbolKind k) {
    switch (k) {
        case minic::SymbolKind::Variable:  return "variable";
        case minic::SymbolKind::Constant:  return "constant";
        case minic::SymbolKind::Function:  return "function";
        case minic::SymbolKind::Parameter: return "parameter";
    }
    return "?";
}
// All symbols in declaration order (including those of scopes that have already been closed).
static void printSymbols(const minic::SymbolTable& table) {
    std::cout << "Symbol table (declaration order):\n";
    std::cout << "  " << std::left << std::setw(7) << "scope" << std::setw(11) << "kind"
              << std::setw(7) << "type" << std::setw(14) << "name" << std::setw(9) << "at"
              << "details\n";
    for (const auto& s : table.all()) {
        std::string details;
        if (s.isFunction()) {
            details = "params(";
            for (size_t i = 0; i < s.paramTypes.size(); ++i) details += (i ? ", " : "") + s.paramTypes[i];
            details += ")";
        } else {
            if (s.isArray) {
                details = "array[" + std::to_string(s.arraySize) + "]";
                if (!s.initList.empty()) details += " init-list(" + std::to_string(s.initList.size()) + ")";
            }
            if (s.constValue) {
                std::string v = (s.type == "bool") ? (*s.constValue ? "true" : "false")
                                                   : std::to_string(*s.constValue);
                details += (details.empty() ? "" : " ") + std::string("init=") + v;
            } else if (s.initExpr) {
                details += (details.empty() ? "" : " ") + std::string("init=<expr>");
            }
        }
        std::cout << "  " << std::left << std::setw(7) << s.scopeLevel << std::setw(11) << kindName(s.kind)
                  << std::setw(7) << s.type << std::setw(14) << s.name
                  << std::setw(9) << (std::to_string(s.line) + ":" + std::to_string(s.column))
                  << details << "\n";
    }
}
int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: semantic_demo <file.mc> [--ast] [--symbols]\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot open file: " << argv[1] << "\n";
        return 2;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    bool showAst = false, showSymbols = false;
    bool force = false;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--ast") showAst = true;
        else if (a == "--symbols") showSymbols = true;
        else if (a == "--force") force = true;
    }

    const auto scanResult = minic::scanWithRecovery(ss.str());
    if (!scanResult.errors.empty()) {
        for (const auto& error : scanResult.errors) {
            std::cerr << error.format() << '\n';
        }
        return 1;
    }
    minic::ParseResult r = minic::parse(scanResult.tokens);
    if (!r.errors.empty()) {
        for (auto& e : r.errors)
            std::cerr << "Syntax error at " << e.line << ":" << e.column << ": " << e.message << "\n";
        return 1;                                   // semantic analysis is skipped after syntax errors
    }
    minic::SemanticAnalyzer analyzer;
    bool semanticOk = analyzer.analyze(*r.ast);

if (!semanticOk) {
    for (auto& e : analyzer.errors())
        std::cerr << e.format() << "\n";

    if (!force)
        return 1;
}

// Print AST and Symbol Table
if (showAst)
    std::cout << minic::dump(*r.ast) << "\n";

if (showSymbols)
    printSymbols(analyzer.symbols());

if (semanticOk)
    std::cout << "Semantic analysis OK\n";

return semanticOk ? 0 : 1;
    // The tree is printed only AFTER the analysis, so annotatedType/symbol are already filled in.
    if (showAst) std::cout << minic::dump(*r.ast) << "\n";
    if (showSymbols) printSymbols(analyzer.symbols());
    std::cout << "Semantic analysis OK\n";
    return 0;
}
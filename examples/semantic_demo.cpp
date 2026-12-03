#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "minic/parser.hpp"
#include "minic/scanner.hpp"
#include "minic/semantic.hpp"
int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: semantic_demo <file.mc> [--ast]\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot open file: " << argv[1] << "\n";
        return 2;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    bool showAst = argc > 2 && std::string(argv[2]) == "--ast";

    std::vector<minic::Token> tokens;
    try {
        tokens = minic::scan(ss.str());
    } catch (const std::exception& e) {
        std::string msg = e.what();
        if (msg.rfind("Lexical error", 0) != 0) msg = "Lexical error: " + msg;
        std::cout << msg << "\n";
        return 1;
    }

    minic::ParseResult r = minic::parse(tokens);
    if (!r.errors.empty()) {
        for (auto& e : r.errors)
            std::cout << "Syntax error at " << e.line << ":" << e.column << ": " << e.message << "\n";
        return 1;                                  
    }
    if (showAst) std::cout << minic::dump(*r.ast) << "\n";

    minic::SemanticAnalyzer analyzer;
    if (!analyzer.analyze(*r.ast)) {
        for (auto& e : analyzer.errors()) std::cout << e.format() << "\n";
        return 1;
    }
    std::cout << "Semantic analysis OK\n";
    return 0;
}
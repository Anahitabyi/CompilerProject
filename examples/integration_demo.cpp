#include "minic/parser.hpp"

#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: integration_demo <file.mc>\n";
        return 2;
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "Cannot open: " << argv[1] << '\n';
        return 2;
    }
    try {
        const std::string source((std::istreambuf_iterator<char>(input)),
                                 std::istreambuf_iterator<char>());
        const auto scanResult = minic::scanWithRecovery(source);
        if (!scanResult.errors.empty()) {
            for (const auto& error : scanResult.errors) {
                std::cerr << "Lexical error: " << error << '\n';
            }
            return 1;
        }
        const auto result = minic::parse(scanResult.tokens);
        for (const auto& error : result.errors) {
            std::cerr << "Syntax error at " << error.line << ':' << error.column
                      << ": " << error.message << '\n';
        }
        if (!result.errors.empty()) return 1;
        std::cout << minic::dump(*result.ast) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

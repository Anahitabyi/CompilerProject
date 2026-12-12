#include "minic/scanner.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    try {
        std::string source = "int x = 2;";

        if (argc > 1 && std::string(argv[1]) == "--file") {
            if (argc != 3)
                throw std::runtime_error("Usage: scanner_demo --file <path>");

            std::ifstream file(argv[2], std::ios::binary);
            if (!file)
                throw std::runtime_error("Cannot open file: " + std::string(argv[2]));

            source.assign(std::istreambuf_iterator<char>(file),
                          std::istreambuf_iterator<char>());
        } else if (argc > 1) {
            source = argv[1];
        }

        const auto scanResult = minic::scanWithRecovery(source);
        if (!scanResult.errors.empty()) {
            for (const auto& error : scanResult.errors) {
                std::cerr << "Lexical error: " << error << '\n';
            }
            return 1;
        }
        for (const auto& token : scanResult.tokens) {
            std::cout << token.category << " [" << token.lexeme << "] "
                      << token.line << ":" << token.column << '\n';
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

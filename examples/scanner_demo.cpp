#include "minic/scanner.hpp"
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        for (const auto& t : minic::scan(argc > 1 ? argv[1] : "int x = 2;"))
            std::cout << t.category << " [" << t.lexeme << "] " << t.line << ":" << t.column << "\n";
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}

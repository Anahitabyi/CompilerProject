#include "minic/scanner.hpp"
#include <iostream>
#include <stdexcept>

using minic::Token;
void check(const std::string& input, const std::vector<Token>& expected) {
    auto actual = minic::scan(input);
    if (actual.size() != expected.size()) throw std::runtime_error(input);
    for (std::size_t i = 0; i < actual.size(); ++i) {
        const auto& a = actual[i];
        const auto& e = expected[i];
        if (a.category != e.category || a.lexeme != e.lexeme || a.line != e.line || a.column != e.column)
            throw std::runtime_error(input + " token " + std::to_string(i));
    }
    std::cout << "PASS " << input << "\n";
}
int main() {
    check("int x = 2;", {{"KW_INT","int",1,1},{"IDENT","x",1,5},{"ASSIGN","=",1,7},{"INT_LITERAL","2",1,9},{"SEMICOLON",";",1,10},{"EOF","",1,11}});
    check("if ifx", {{"KW_IF","if",1,1},{"IDENT","ifx",1,4},{"EOF","",1,7}});
    check("a=b", {{"IDENT","a",1,1},{"ASSIGN","=",1,2},{"IDENT","b",1,3},{"EOF","",1,4}});
    check("a==b", {{"IDENT","a",1,1},{"EQ","==",1,2},{"IDENT","b",1,4},{"EOF","",1,5}});
    check("x++", {{"IDENT","x",1,1},{"INC","++",1,2},{"EOF","",1,4}});
    check("a[12];", {{"IDENT","a",1,1},{"LBRACK","[",1,2},{"INT_LITERAL","12",1,3},{"RBRACK","]",1,5},{"SEMICOLON",";",1,6},{"EOF","",1,7}});
}

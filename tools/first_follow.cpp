#include <regex>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Sequence = std::vector<std::string>;
using Alternatives = std::vector<Sequence>;
using TokenSet = std::set<std::string>;
using RuleSets = std::map<std::string, TokenSet>;

struct Grammar {
    std::map<std::string, Alternatives> rules;
    std::vector<std::string> originalNames;
    std::vector<std::string> generatedNames;
};

struct Lexeme {
    std::string text;
    std::size_t line;
};

bool isLetter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool isNameChar(char c) {
    return isLetter(c) || (c >= '0' && c <= '9') || c == '_';
}

std::runtime_error grammarError(std::size_t line, const std::string& message) {
    return std::runtime_error("line " + std::to_string(line) + ": " + message);
}

std::vector<Lexeme> tokenize(const std::string& source) {
    std::vector<Lexeme> tokens;
    const std::string punctuation = "|;()[]{}";
    std::size_t line = 1;
    // The UTF-8 byte literals keep this source file portable across Windows builds.
    std::size_t pos = source.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;

    while (pos < source.size()) {
        const char c = source[pos];
        if (c == '\n' || c == '\r') {
            ++line;
            ++pos;
            if (c == '\r' && pos < source.size() && source[pos] == '\n') {
                ++pos;
            }
        } else if (c == ' ' || c == '\t') {
            ++pos;
        } else if (c == '#') {
            while (pos < source.size() && source[pos] != '\n' && source[pos] != '\r') {
                ++pos;
            }
        } else if (source.compare(pos, 2, "(*") == 0) {
            const auto end = source.find("*)", pos + 2);
            if (end == std::string::npos) {
                throw grammarError(line, "unclosed grammar comment");
            }
            for (; pos < end; ++pos) {
                if (source[pos] == '\n' ||
                    (source[pos] == '\r' && source[pos + 1] != '\n')) {
                    ++line;
                }
            }
            pos = end + 2;
        } else if (source.compare(pos, 3, "::=") == 0) {
            tokens.push_back({"::=", line});
            pos += 3;
        } else if (source.compare(pos, 2, "\xCE\xB5") == 0) {
            tokens.push_back({"eps", line});
            pos += 2;
        } else if (punctuation.find(c) != std::string::npos) {
            tokens.push_back({std::string(1, c), line});
            ++pos;
        } else if (isLetter(c) || c == '_') {
            const auto start = pos++;
            while (pos < source.size() && isNameChar(source[pos])) {
                ++pos;
            }
            tokens.push_back({source.substr(start, pos - start), line});
        } else {
            throw grammarError(line, "unexpected character in grammar");
        }
    }

    tokens.push_back({"", line});
    return tokens;
}

class GrammarReader {
public:
    explicit GrammarReader(std::vector<Lexeme> tokens) : tokens_(std::move(tokens)) {}

    Grammar read() {
        while (!current().text.empty()) {
            const std::string lhs = name();
            if (lhs == "eps") {
                fail("eps is reserved for the empty sequence");
            }
            expect("::=");
            auto [rule, inserted] = grammar_.rules.try_emplace(lhs);
            if (inserted) {
                grammar_.originalNames.push_back(lhs);
            }
            auto options = readAlternatives(";");
            for (auto& option : options) {
                rule->second.push_back(std::move(option));
            }
            expect(";");
        }
        if (grammar_.originalNames.empty()) {
            fail("the grammar has no productions");
        }
        return std::move(grammar_);
    }

private:
    const Lexeme& current() const { return tokens_[pos_]; }

    [[noreturn]] void fail(const std::string& message) const {
        throw grammarError(current().line, message);
    }

    void expect(const std::string& symbol) {
        if (current().text != symbol) {
            fail("expected " + symbol);
        }
        ++pos_;
    }

    std::string name() {
        const auto& text = current().text;
        if (text.empty() || !(isLetter(text.front()) || text.front() == '_')) {
            fail("expected a token or rule name");
        }
        return tokens_[pos_++].text;
    }

    Alternatives readAlternatives(const std::string& closing) {
        Alternatives result;
        while (true) {
            Sequence sequence;
            if (current().text == "eps") {
                ++pos_;
                if (current().text != closing && current().text != "|") {
                    fail("eps must be the only symbol in its alternative");
                }
            } else {
                while (current().text != closing && current().text != "|") {
                    sequence.push_back(readItem());
                }
                if (sequence.empty()) {
                    fail("empty alternative: write eps explicitly");
                }
            }
            result.push_back(std::move(sequence));
            if (current().text == closing) {
                return result;
            }
            expect("|");
        }
    }

    std::string readItem() {
        const std::string opening = current().text;
        std::string closing;
        if (opening == "(") {
            closing = ")";
        } else if (opening == "[") {
            closing = "]";
        } else if (opening == "{") {
            closing = "}";
        } else {
            if (opening == "eps") {
                fail("eps must be the only symbol in its alternative");
            }
            return name();
        }

        ++pos_;
        auto options = readAlternatives(closing);
        expect(closing);

        // Replace EBNF groups with internal BNF rules. For repetition,
        // append the rule itself to each body and add an empty alternative.
        const std::string helper = "@" + std::to_string(grammar_.generatedNames.size() + 1);
        grammar_.generatedNames.push_back(helper);
        if (opening == "{") {
            for (auto& option : options) {
                option.push_back(helper);
            }
        }
        if (opening != "(") {
            options.emplace_back();
        }
        grammar_.rules.emplace(helper, std::move(options));
        return helper;
    }

    std::vector<Lexeme> tokens_;
    std::size_t pos_ = 0;
    Grammar grammar_;
};

std::string findStartRule(const Grammar& grammar) {
    if (grammar.rules.count("Program") != 0) {
        return "Program";
    }
    return grammar.originalNames.front();
}

void validateSymbols(const Grammar& grammar) {
    for (const auto& [lhs, choices] : grammar.rules) {
        for (const auto& choice : choices) {
            for (const auto& symbol : choice) {
                // In Shima's notation, terminal categories are uppercase.
                if (grammar.rules.count(symbol) == 0 &&
                    symbol.find_first_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos) {
                    throw std::runtime_error("undefined rule '" + symbol + "' used in " + lhs);
                }
            }
        }
    }
}

struct SequenceFirst {
    TokenSet terminals;
    bool nullable = true;
};

// FIRST of a sequence, starting at an arbitrary symbol. Empty is kept
// separately so it can never accidentally enter a FOLLOW set.
SequenceFirst firstOf(const Sequence& sequence, std::size_t start, const RuleSets& first) {
    SequenceFirst result;
    for (std::size_t i = start; i < sequence.size(); ++i) {
        const auto& symbol = sequence[i];
        const auto rule = first.find(symbol);
        if (rule == first.end()) {
            result.terminals.insert(symbol);
            result.nullable = false;
            break;
        }
        for (const auto& token : rule->second) {
            if (token != "eps") {
                result.terminals.insert(token);
            }
        }
        if (rule->second.count("eps") == 0) {
            result.nullable = false;
            break;
        }
    }
    return result;
}

bool addAll(TokenSet& destination, const TokenSet& source) {
    const auto oldSize = destination.size();
    destination.insert(source.begin(), source.end());
    return oldSize != destination.size();
}

RuleSets computeFirst(const Grammar& grammar) {
    RuleSets first;
    for (const auto& entry : grammar.rules) {
        first.try_emplace(entry.first);
    }
    bool changed;
    do {
        changed = false;
        for (const auto& [lhs, choices] : grammar.rules) {
            for (const auto& choice : choices) {
                auto set = firstOf(choice, 0, first);
                if (set.nullable) {
                    set.terminals.insert("eps");
                }
                changed |= addAll(first.at(lhs), set.terminals);
            }
        }
    } while (changed);
    return first;
}

RuleSets computeFollow(const Grammar& grammar, const RuleSets& first,
                       const std::string& startRule) {
    RuleSets follow;
    for (const auto& entry : grammar.rules) {
        follow.try_emplace(entry.first);
    }
    follow.at(startRule).insert("$");

    bool changed;
    do {
        changed = false;
        for (const auto& [lhs, choices] : grammar.rules) {
            for (const auto& choice : choices) {
                for (std::size_t i = 0; i < choice.size(); ++i) {
                    auto current = follow.find(choice[i]);
                    if (current == follow.end()) {
                        continue;
                    }
                    const auto suffix = firstOf(choice, i + 1, first);
                    changed |= addAll(current->second, suffix.terminals);
                    if (suffix.nullable && current->first != lhs) {
                        changed |= addAll(current->second, follow.at(lhs));
                    }
                }
            }
        }
    } while (changed);
    return follow;
}

std::string formatSet(const TokenSet& entries) {
    std::string result = "{";
    std::string separator = " ";
    for (const auto& entry : entries) {
        result += separator + entry;
        separator = ", ";
    }
    if (!entries.empty()) {
        result += " ";
    }
    return result + "}";
}

void writeTable(std::ostream& out, const std::vector<std::string>& names,
                const RuleSets& first, const RuleSets& follow) {
    out << "| Nonterminal | Nullable | FIRST | FOLLOW |\n"
           "|---|---|---|---|\n";
    for (const auto& name : names) {
        const auto& starts = first.at(name);
        out << "| `" << name << "` | " << (starts.count("eps") ? "yes" : "no")
            << " | `" << formatSet(starts) << "` | `"
            << formatSet(follow.at(name)) << "` |\n";
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        std::cerr << "Usage: first_follow <grammar-file> <report.md> [source-commit]\n";
        return 2;
    }

    try {
        const std::filesystem::path inputPath = argv[1];
        const std::filesystem::path outputPath = argv[2];
        if (std::filesystem::exists(outputPath) &&
            std::filesystem::equivalent(inputPath, outputPath)) {
            throw std::runtime_error("the output file must differ from the input grammar");
        }
        std::ifstream input(inputPath, std::ios::binary);
        if (!input) {
            throw std::runtime_error("cannot open the input grammar");
        }
        const std::string source((std::istreambuf_iterator<char>(input)),
                                 std::istreambuf_iterator<char>());
        const std::regex terminalLine(
            R"(^[A-Z][A-Z0-9_]*[ ]*=[^\r\n]*)",
            std::regex::ECMAScript | std::regex::multiline);
        const auto productions = std::regex_replace(source, terminalLine, "");
        const auto grammar = GrammarReader(tokenize(productions)).read();
        validateSymbols(grammar);
        const auto startRule = findStartRule(grammar);
        const auto first = computeFirst(grammar);
        const auto follow = computeFollow(grammar, first, startRule);

        std::ofstream out(outputPath);
        if (!out) {
            throw std::runtime_error("cannot open the output report");
        }
        out << "# Nullable, FIRST and FOLLOW\n\n"
            << "- Input grammar: `" << inputPath.filename().string() << "`\n"
            << "- Source commit: `" << (argc == 4 ? argv[3] : "not supplied") << "`\n"
            << "- Input notation: " << (grammar.generatedNames.empty() ? "BNF" : "EBNF (normalized internally)") << "\n"
            << "- Start symbol: `" << startRule << "`\n"
            << "- Original nonterminals: " << grammar.originalNames.size() << "\n\n"
            << "`eps` is the empty sequence. `$` is the end-of-input marker used for\n"
               "FOLLOW of the start symbol. `EOF`, if present in a production, is an\n"
               "explicit terminal from the input grammar.\n\n";
        writeTable(out, grammar.originalNames, first, follow);
        if (!grammar.generatedNames.empty()) {
            out << "\n## Internal EBNF helper rules\n\n"
                   "These names were introduced for groups, optional parts and repetition.\n\n";
            writeTable(out, grammar.generatedNames, first, follow);
        }
        out.close();
        if (!out) {
            throw std::runtime_error("failed to write the report");
        }
        std::cout << "Wrote " << argv[2] << '\n';
    } catch (const std::exception& error) {
        std::cerr << argv[1] << ": " << error.what() << '\n';
        return 1;
    }
}

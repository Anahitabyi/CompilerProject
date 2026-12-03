#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using Tokens = set<string>;

struct Sets {
    Tokens first;
    Tokens follow;
};

string readFile(const string& path) {
    ifstream input(path);
    if (!input) throw runtime_error("Cannot open " + path);
    return string(istreambuf_iterator<char>(input), istreambuf_iterator<char>());
}

Tokens readSet(string text) {
    for (char& ch : text) {
        if (ch == ',') ch = ' ';
    }
    istringstream words(text);
    Tokens result;
    for (string token; words >> token;) result.insert(token);
    return result;
}

int main(int argc, char** argv) {
    try {
        if (argc != 4) {
            throw runtime_error("Usage: parsing_table grammar.bnf sets.md table.md");
        }

        // Read the FIRST and FOLLOW columns of Anahita's BNF report.
        map<string, Sets> sets;
        const string report = readFile(argv[2]);
        const regex row(R"(\| `(\w+)` \| (?:yes|no) \| `\{([^}]*)\}` \| `\{([^}]*)\}` \|)");
        for (sregex_iterator it(report.begin(), report.end(), row), end; it != end; ++it) {
            sets[(*it)[1].str()] = {readSet((*it)[2]), readSet((*it)[3])};
        }

        // Read the BNF productions and drop grammar comments.
        const string grammar = regex_replace(
            readFile(argv[1]), regex(R"(\(\*[\s\S]*?\*\))"), " ");
        const regex rule(R"((\w+)\s*::=\s*([^;]+);)");
        map<pair<string, string>, vector<string>> table;
        set<string> names;

        for (sregex_iterator it(grammar.begin(), grammar.end(), rule), end; it != end; ++it) {
            const string lhs = (*it)[1];
            if (!sets.count(lhs)) throw runtime_error("Missing FIRST/FOLLOW for " + lhs);
            names.insert(lhs);
            istringstream alternatives((*it)[2].str());

            for (string option; getline(alternatives, option, '|');) {
                istringstream words(option);
                string rhs;
                Tokens lookahead;
                bool nullable = true;

                for (string symbol; words >> symbol;) {
                    if (!rhs.empty()) rhs += " ";
                    rhs += symbol;
                    if (!nullable || symbol == "eps") continue;

                    auto entry = sets.find(symbol);
                    if (entry == sets.end()) {
                        lookahead.insert(symbol);
                        nullable = false;
                    } else {
                        for (const string& token : entry->second.first) {
                            if (token != "eps") lookahead.insert(token);
                        }
                        nullable = entry->second.first.count("eps") != 0;
                    }
                }
                if (nullable) {
                    const Tokens& follow = sets.at(lhs).follow;
                    lookahead.insert(follow.begin(), follow.end());
                }
                for (const string& token : lookahead) {
                    table[{lhs, token}].push_back(rhs);
                }
            }
        }

        if (names.empty() || names.size() != sets.size()) {
            throw runtime_error("Grammar and report nonterminals differ.");
        }

        smatch metadata;
        const regex header(R"(Input grammar: `([^`]+)`\s+- Source commit: `([^`]+)`)");
        if (!regex_search(report, metadata, header) ||
            metadata[1].str() != filesystem::path(argv[1]).filename().string()) {
            throw runtime_error("The report must match the input grammar.");
        }

        vector<pair<string, string>> conflicts;
        for (const auto& [cell, options] : table) {
            if (options.size() > 1) conflicts.push_back(cell);
        }

        ofstream out(argv[3]);
        if (!out) throw runtime_error("Cannot write the table.");
        out << "# MiniC predictive parsing table\n\n"
            << "Grammar: `" << metadata[1] << "`, commit `" << metadata[2] << "`.\n\n"
            << names.size() << " nonterminals, " << table.size() << " populated cells.\n"
            << "Omitted cells indicate syntax errors.\n\n";
        for (const auto& [name, token] : conflicts) {
            out << "- Conflict: `" << name << "` on `" << token << "`.\n";
        }
        out << "\n| Nonterminal | Lookahead | Production choices |\n|---|---|---|\n";
        for (const auto& [cell, options] : table) {
            out << "| `" << cell.first << "` | `" << cell.second << "` | ";
            for (size_t i = 0; i < options.size(); ++i) {
                if (i) out << " / ";
                out << '`' << cell.first << " -> " << options[i] << '`';
            }
            out << " |\n";
        }
        out.close();
        if (!out) throw runtime_error("Could not finish writing the table.");
        cout << "Nonterminals: " << names.size() << ", cells: " << table.size()
             << ", conflicts: " << conflicts.size() << '\n';
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}

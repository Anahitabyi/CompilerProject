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

        // These checks apply to the team's frozen v4 grammar.
        if (names.size() != 51 || sets.size() != 51 || table.size() != 401) {
            throw runtime_error("Unexpected v4 counts. Check the grammar and BNF report.");
        }
        vector<pair<string, string>> conflicts;
        for (const auto& [cell, options] : table) {
            if (options.size() > 1) conflicts.push_back(cell);
        }
        if (conflicts != vector<pair<string, string>>{{"ElsePart", "KW_ELSE"}}) {
            throw runtime_error("Unexpected conflict list for v4.");
        }

        ofstream out(argv[3]);
        if (!out) throw runtime_error("Cannot write the table.");
        out << "# MiniC v4 predictive parsing table\n\n"
            << "Grammar: `grammar_ll1-v4.bnf.txt`, commit `87a8deb`.\n\n"
            << "51 nonterminals, 401 populated cells. An omitted cell is a syntax error.\n\n"
            << "Conflict: `ElsePart` on `KW_ELSE`. In "
            << "`if (a) if (b) print(1); else print(2);`, "
            << "the v4 convention attaches `else` to the inner `if`. "
            << "Both candidate productions appear below.\n\n"
            << "| Nonterminal | Lookahead | Production choices |\n|---|---|---|\n";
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
        cout << "PASS: 51 nonterminals, 401 cells, 1 conflict (ElsePart, KW_ELSE).\n";
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}

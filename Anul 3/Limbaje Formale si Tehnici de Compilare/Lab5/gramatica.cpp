#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <set>
#include <map>
#include <queue>
#include <cctype>

using namespace std;

class Gramatica {
private:
    char startSymbol = '\0';
    char epsilon = '#';
    set<char> nonTerminals;
    set<char> terminals;
    map<char, vector<string>> productions;

    string trim(const string& str) const {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == string::npos) return "";
        size_t last = str.find_last_not_of(" \t\r\n");
        return str.substr(first, last - first + 1);
    }

public:
    bool readFromFile(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Eroare la deschiderea fisierului '" << filename << "'!\n";
            return false;
        }

        string line;
        while (getline(fin, line)) {
            line = trim(line);
            if (line.empty()) continue;

            size_t arrowPos = line.find("->");
            if (arrowPos == string::npos) continue;

            string lhsStr = trim(line.substr(0, arrowPos));
            if (lhsStr.empty()) continue;

            char lhs = lhsStr[0];
            if (startSymbol == '\0') {
                startSymbol = lhs;
            }
            nonTerminals.insert(lhs);

            string rhsPart = line.substr(arrowPos + 2);
            size_t pos = 0;
            while (pos <= rhsPart.size()) {
                size_t barPos = rhsPart.find('|', pos);
                string prod = (barPos == string::npos)
                                  ? trim(rhsPart.substr(pos))
                                  : trim(rhsPart.substr(pos, barPos - pos));

                if (!prod.empty()) {
                    productions[lhs].push_back(prod);
                    for (char c : prod) {
                        if (c == epsilon) continue;
                        if (isupper(static_cast<unsigned char>(c))) {
                            nonTerminals.insert(c);
                        } else {
                            terminals.insert(c);
                        }
                    }
                }

                if (barPos == string::npos) break;
                pos = barPos + 1;
            }
        }

        fin.close();
        return startSymbol != '\0';
    }

    void printEpsilonProductions() const {
        cout << "Epsilon-productiile gramaticii (epsilon = '" << epsilon << "'):\n";
        bool found = false;
        for (const auto& entry : productions) {
            char lhs = entry.first;
            for (const string& rhs : entry.second) {
                if (rhs.size() == 1 && rhs[0] == epsilon) {
                    cout << "  " << lhs << " -> " << epsilon << "\n";
                    found = true;
                }
            }
        }
        if (!found) {
            cout << "  Gramatica nu contine epsilon-productii.\n";
        }
    }

    bool hasUnusableSymbols() const {
        set<char> generative;
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& entry : productions) {
                char lhs = entry.first;
                if (generative.count(lhs)) continue;

                for (const string& rhs : entry.second) {
                    bool allGen = true;
                    for (char c : rhs) {
                        if (c == epsilon || terminals.count(c)) continue;
                        if (!generative.count(c)) {
                            allGen = false;
                            break;
                        }
                    }
                    if (allGen) {
                        generative.insert(lhs);
                        changed = true;
                        break;
                    }
                }
            }
        }

        set<char> accessible;
        if (generative.count(startSymbol)) {
            queue<char> q;
            accessible.insert(startSymbol);
            q.push(startSymbol);

            while (!q.empty()) {
                char curr = q.front();
                q.pop();

                auto it = productions.find(curr);
                if (it == productions.end()) continue;

                for (const string& rhs : it->second) {
                    bool validProd = true;
                    for (char c : rhs) {
                        if (isupper(static_cast<unsigned char>(c)) && !generative.count(c)) {
                            validProd = false;
                            break;
                        }
                    }
                    if (!validProd) continue;

                    for (char c : rhs) {
                        if (c == epsilon) continue;
                        if (!accessible.count(c)) {
                            accessible.insert(c);
                            if (isupper(static_cast<unsigned char>(c))) {
                                q.push(c);
                            }
                        }
                    }
                }
            }
        }

        vector<char> unusable;
        for (char nt : nonTerminals) {
            if (!generative.count(nt) || !accessible.count(nt)) {
                unusable.push_back(nt);
            }
        }
        for (char t : terminals) {
            if (!accessible.count(t)) {
                unusable.push_back(t);
            }
        }

        if (unusable.empty()) {
            cout << "Gramatica NU are simboluri neutilizabile.\n";
            return false;
        } else {
            cout << "DA, gramatica ARE simboluri neutilizabile: ";
            for (size_t i = 0; i < unusable.size(); ++i) {
                cout << unusable[i] << (i + 1 < unusable.size() ? ", " : "\n");
            }
            return true;
        }
    }
};

int main() {
    Gramatica g;
    if (!g.readFromFile("gramatica.txt")) {
        return 1;
    }

    g.printEpsilonProductions();
    cout << "\n";
    g.hasUnusableSymbols();

    return 0;
}
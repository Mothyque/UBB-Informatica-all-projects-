#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <set>
#include <map>
#include <stack>
#include <algorithm>

using namespace std;

const string EPS = "#";
const string EOF_SYM = "$";

struct Production {
    string lhs;
    vector<string> rhs;  
};

class LL1Parser {
private:
    string startSymbol;
    set<string> nonTerminals;
    set<string> terminals;
    vector<Production> productions;

    map<string, set<string>> FIRST;
    map<string, set<string>> FOLLOW;
    map<string, map<string, int>> parseTable;
    bool isLL1 = true;

    bool isNonTerminal(const string& sym) const {
        return nonTerminals.count(sym) > 0;
    }

    vector<string> tokenize(const string& s) const {
        vector<string> res;
        stringstream ss(s);
        string tok;
        while (ss >> tok) res.push_back(tok);
        return res;
    }

public:
    bool loadGrammar(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cerr << "Eroare la deschiderea fisierului de gramatica: " << filename << "\n";
            return false;
        }

        string line;
        vector<pair<string, vector<string>>> rawRules;
        while (getline(fin, line)) {
            size_t arrow = line.find("->");
            if (arrow == string::npos) continue;

            string lhs = line.substr(0, arrow);
            lhs.erase(remove_if(lhs.begin(), lhs.end(), ::isspace), lhs.end());
            if (lhs.empty()) continue;

            if (startSymbol.empty()) startSymbol = lhs;
            nonTerminals.insert(lhs);

            string rhsAll = line.substr(arrow + 2);
            size_t pos = 0;
            while (pos <= rhsAll.size()) {
                size_t bar = rhsAll.find('|', pos);
                string alt = (bar == string::npos) ? rhsAll.substr(pos) : rhsAll.substr(pos, bar - pos);
                vector<string> rhsTokens = tokenize(alt);
                if (!rhsTokens.empty()) {
                    rawRules.push_back({lhs, rhsTokens});
                }
                if (bar == string::npos) break;
                pos = bar + 1;
            }
        }
        fin.close();

        for (const auto& r : rawRules) {
            productions.push_back({r.first, r.second});
            for (const string& sym : r.second) {
                if (sym != EPS && !isNonTerminal(sym)) {
                    terminals.insert(sym);
                }
            }
        }
        return !startSymbol.empty();
    }

    void computeFIRST() {
        for (const string& t : terminals) {
            FIRST[t].insert(t);
        }
        FIRST[EPS].insert(EPS);

        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& prod : productions) {
                size_t before = FIRST[prod.lhs].size();

                bool allHaveEps = true;
                for (const string& sym : prod.rhs) {
                    if (sym == EPS) {
                        FIRST[prod.lhs].insert(EPS);
                        break;
                    }
                    for (const string& f : FIRST[sym]) {
                        if (f != EPS) FIRST[prod.lhs].insert(f);
                    }
                    if (!FIRST[sym].count(EPS)) {
                        allHaveEps = false;
                        break;
                    }
                }
                if (allHaveEps) {
                    FIRST[prod.lhs].insert(EPS);
                }

                if (FIRST[prod.lhs].size() > before) changed = true;
            }
        }
    }

    set<string> getFirstOfSequence(const vector<string>& seq, size_t startIdx = 0) const {
        set<string> res;
        bool allHaveEps = true;
        for (size_t i = startIdx; i < seq.size(); ++i) {
            const string& sym = seq[i];
            if (sym == EPS) {
                res.insert(EPS);
                allHaveEps = true;
                break;
            }
            auto it = FIRST.find(sym);
            if (it != FIRST.end()) {
                for (const string& f : it->second) {
                    if (f != EPS) res.insert(f);
                }
                if (!it->second.count(EPS)) {
                    allHaveEps = false;
                    break;
                }
            } else {
                res.insert(sym);
                allHaveEps = false;
                break;
            }
        }
        if (allHaveEps) res.insert(EPS);
        return res;
    }

    void computeFOLLOW() {
        FOLLOW[startSymbol].insert(EOF_SYM);

        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& prod : productions) {
                for (size_t i = 0; i < prod.rhs.size(); ++i) {
                    const string& B = prod.rhs[i];
                    if (!isNonTerminal(B)) continue;

                    size_t before = FOLLOW[B].size();
                    set<string> firstBeta = getFirstOfSequence(prod.rhs, i + 1);

                    for (const string& f : firstBeta) {
                        if (f != EPS) FOLLOW[B].insert(f);
                    }
                    if (firstBeta.count(EPS)) {
                        for (const string& f : FOLLOW[prod.lhs]) {
                            FOLLOW[B].insert(f);
                        }
                    }

                    if (FOLLOW[B].size() > before) changed = true;
                }
            }
        }
    }

    bool buildTable() {
        isLL1 = true;
        for (int idx = 0; idx < (int)productions.size(); ++idx) {
            const auto& prod = productions[idx];
            set<string> firstAlpha = getFirstOfSequence(prod.rhs);

            for (const string& a : firstAlpha) {
                if (a != EPS) {
                    if (parseTable[prod.lhs].count(a)) {
                        cerr << "Conflict LL(1) la M[" << prod.lhs << ", " << a << "]!\n";
                        isLL1 = false;
                    } else {
                        parseTable[prod.lhs][a] = idx;
                    }
                }
            }

            if (firstAlpha.count(EPS)) {
                for (const string& b : FOLLOW[prod.lhs]) {
                    if (parseTable[prod.lhs].count(b)) {
                        cerr << "Conflict LL(1) (prin epsilon) la M[" << prod.lhs << ", " << b << "]!\n";
                        isLL1 = false;
                    } else {
                        parseTable[prod.lhs][b] = idx;
                    }
                }
            }
        }
        return isLL1;
    }

    void printSets() const {
    cout << "=== FIRST ===\n";
    for (const string& nt : nonTerminals) {
        cout << "FIRST(" << nt << ") = { ";
        auto it = FIRST.find(nt);
        if (it != FIRST.end()) {
            for (const string& s : it->second) cout << s << " ";
        }
        cout << "}\n";
    }
    cout << "\n=== FOLLOW ===\n";
    for (const string& nt : nonTerminals) {
        cout << "FOLLOW(" << nt << ") = { ";
        auto it = FOLLOW.find(nt);
        if (it != FOLLOW.end()) {
            for (const string& s : it->second) cout << s << " ";
        }
        cout << "}\n";
    }
    cout << "\n";
}

    bool parse(const vector<string>& inputTokens) const {
        if (!isLL1) {
            cout << "Gramatica NU este LL(1)! Nu se poate realiza analiza.\n";
            return false;
        }

        vector<string> w = inputTokens;
        w.push_back(EOF_SYM);

        stack<string> st;
        st.push(EOF_SYM);
        st.push(startSymbol);

        vector<int> usedProductions;
        size_t ip = 0;

        while (!st.empty()) {
            string top = st.top();
            string curr = w[ip];

            if (top == EOF_SYM && curr == EOF_SYM) {
                cout << "Secventa este ACCEPTATA!\nSirul productiilor (derivare stanga):\n";
                for (int pIdx : usedProductions) {
                    const auto& p = productions[pIdx];
                    cout << "  " << p.lhs << " -> ";
                    for (const string& s : p.rhs) cout << s << " ";
                    cout << "\n";
                }
                return true;
            }

            if (!isNonTerminal(top)) {
                if (top == curr) {
                    st.pop();
                    ip++;
                } else {
                    cout << "EROARE sintactica! Se astepta '" << top << "', s-a gasit '" << curr << "' (pozitia " << ip << ").\n";
                    return false;
                }
            } else {
                auto rowIt = parseTable.find(top);
                if (rowIt != parseTable.end() && rowIt->second.count(curr)) {
                    int pIdx = rowIt->second.at(curr);
                    usedProductions.push_back(pIdx);
                    st.pop();

                    const auto& rhs = productions[pIdx].rhs;
                    if (!(rhs.size() == 1 && rhs[0] == EPS)) {
                        for (int i = (int)rhs.size() - 1; i >= 0; --i) {
                            st.push(rhs[i]);
                        }
                    }
                } else {
                    cout << "EROARE sintactica! Nicio intrare in tabelul LL(1) pentru M[" << top << ", " << curr << "] (pozitia " << ip << ").\n";
                    return false;
                }
            }
        }
        return false;
    }
};

vector<string> loadSequenceFromFile(const string& filename) {
    vector<string> seq;
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "Eroare la deschiderea fisierului de intrare: " << filename << "\n";
        return seq;
    }

    string line;
    bool isFIP = false;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        if (line.find("Cod_Atom") != string::npos) {
            isFIP = true;
            continue;
        }
        if (line.find("---") != string::npos) continue;

        stringstream ss(line);
        string tok;
        if (isFIP) {
            if (ss >> tok) seq.push_back(tok);
        } else {
            while (ss >> tok) seq.push_back(tok);
        }
    }
    return seq;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Utilizare: " << argv[0] << " <fisier_gramatica> <fisier_secventa>\n";
        return 1;
    }

    LL1Parser parser;
    if (!parser.loadGrammar(argv[1])) return 1;

    parser.computeFIRST();
    parser.computeFOLLOW();
    parser.printSets();

    if (parser.buildTable()) {
        cout << "Gramatica ESTE LL(1)!\n\n";
    } else {
        cout << "Gramatica NU este LL(1) (contine conflicte)!\n\n";
        return 1;
    }

    vector<string> inputSeq = loadSequenceFromFile(argv[2]);
    parser.parse(inputSeq);

    return 0;
}
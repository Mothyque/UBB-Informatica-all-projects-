#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using std::string;
using std::vector;

class AF {
private:
    std::set<string> states;
    std::set<char> alphabet;
    string initialState;
    std::set<string> finalStates;
    std::map<std::pair<string, char>, string> transitions;

    static vector<string> split(const string& line) {
        vector<string> result;
        std::stringstream stream(line);
        string token;
        while (std::getline(stream, token, ',')) {
            const size_t first = token.find_first_not_of(" \t\r\n");
            const size_t last = token.find_last_not_of(" \t\r\n");
            if (first != string::npos) {
                result.push_back(token.substr(first, last - first + 1));
            }
        }
        return result;
    }

public:
    bool load(const string& filename) {
        std::ifstream file(filename);
        if (!file) {
            std::cerr << "Nu s-a putut deschide automatul '" << filename << "'.\n";
            return false;
        }

        states.clear();
        alphabet.clear();
        finalStates.clear();
        transitions.clear();

        string line;
        if (!std::getline(file, line)) return false;
        for (const string& symbol : split(line)) {
            if (!symbol.empty()) alphabet.insert(symbol[0]);
        }
        if (!std::getline(file, line)) return false;
        for (const string& state : split(line)) states.insert(state);
        if (!std::getline(file, initialState)) return false;
        if (!std::getline(file, line)) return false;
        for (const string& state : split(line)) finalStates.insert(state);

        while (std::getline(file, line)) {
            const vector<string> parts = split(line);
            if (parts.size() != 3 || parts[2].empty()) {
                std::cerr << "Tranzitie invalida in '" << filename << "': " << line << "\n";
                return false;
            }
            transitions[{parts[0], parts[2][0]}] = parts[1];
        }
        return true;
    }

    string longestAcceptedPrefix(const string& input) const {
        string state = initialState;
        size_t longest = finalStates.count(state) ? 0 : string::npos;

        for (size_t i = 0; i < input.size(); ++i) {
            const auto transition = transitions.find({state, input[i]});
            if (transition == transitions.end()) break;
            state = transition->second;
            if (finalStates.count(state)) longest = i + 1;
        }
        return longest == string::npos ? string() : input.substr(0, longest);
    }
};

const std::map<string, int> COD_ATOM = {
    {"ID", 0}, {"CONST", 1}, {"int", 2}, {"float", 3}, {"Punct", 4},
    {"citeste", 5}, {"afiseaza", 6}, {"if", 7}, {"else", 8}, {"while", 9},
    {"return", 10}, {"=", 11}, {"+", 12}, {"-", 13}, {"*", 14}, {"/", 15},
    {"%", 16}, {"<", 17}, {">", 18}, {"<=", 19}, {">=", 20}, {"==", 21},
    {"!=", 22}, {"(", 23}, {")", 24}, {"{", 25}, {"}", 26}, {";", 27}, {",", 28}
};

class SymbolTable {
private:
    vector<string> symbols;

public:
    int insert(const string& value) {
        const auto position = std::lower_bound(symbols.begin(), symbols.end(), value);
        if (position != symbols.end() && *position == value) {
            return static_cast<int>(position - symbols.begin());
        }
        return static_cast<int>(symbols.insert(position, value) - symbols.begin());
    }

    int find(const string& value) const {
        const auto position = std::lower_bound(symbols.begin(), symbols.end(), value);
        return position != symbols.end() && *position == value
            ? static_cast<int>(position - symbols.begin()) : -1;
    }

    const string& at(size_t index) const { return symbols.at(index); }
    size_t size() const { return symbols.size(); }
};

struct Token {
    string atom;
    string lexeme;
    int line;
};

static bool isNumberContext(const string& previous) {
    return previous.empty() || previous == "=" || previous == "(" || previous == "," ||
           previous == "+" || previous == "-" || previous == "*" || previous == "/" ||
           previous == "%" || previous == "<" || previous == ">" || previous == "<=" ||
           previous == ">=" || previous == "==" || previous == "!=";
}

vector<Token> tokenize(const string& source, const AF& identifiers, const AF& integers,
                       const AF& reals, vector<string>& errors) {
    vector<Token> tokens;
    string previous;
    size_t position = 0;
    int line = 1;

    while (position < source.size()) {
        const char current = source[position];
        if (current == '\n') {
            ++line;
            ++position;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(current))) {
            ++position;
            continue;
        }
        if (current == '/' && position + 1 < source.size() && source[position + 1] == '/') {
            position += 2;
            while (position < source.size() && source[position] != '\n') ++position;
            continue;
        }

        const string rest = source.substr(position);
        const string id = identifiers.longestAcceptedPrefix(rest);
        const string integer = integers.longestAcceptedPrefix(rest);
        const string real = reals.longestAcceptedPrefix(rest);

        string number = real.size() > integer.size() ? real : integer;
        if (!number.empty() && (std::isdigit(static_cast<unsigned char>(current)) ||
            ((current == '+' || current == '-') && isNumberContext(previous)))) {
            tokens.push_back({"CONST", number, line});
            previous = "CONST";
            position += number.size();
            continue;
        }

        if (!id.empty() && (std::isalpha(static_cast<unsigned char>(current)) || current == '_')) {
            const auto keyword = COD_ATOM.find(id);
            if (keyword != COD_ATOM.end() && id != "ID" && id != "CONST") {
                tokens.push_back({id, id, line});
                previous = id;
            } else if (id.size() > 250) {
                errors.push_back("Linia " + std::to_string(line) +
                    ": identificatorul depaseste 250 caractere: '" + id + "'");
            } else {
                tokens.push_back({"ID", id, line});
                previous = "ID";
            }
            position += id.size();
            continue;
        }

        string operatorToken;
        if (position + 1 < source.size()) {
            const string candidate = source.substr(position, 2);
            if (COD_ATOM.count(candidate)) operatorToken = candidate;
        }
        if (operatorToken.empty() && COD_ATOM.count(string(1, current))) {
            operatorToken = string(1, current);
        }
        if (!operatorToken.empty()) {
            tokens.push_back({operatorToken, operatorToken, line});
            previous = operatorToken;
            position += operatorToken.size();
            continue;
        }

        errors.push_back("Linia " + std::to_string(line) +
                         ": caracter necunoscut '" + string(1, current) + "'");
        ++position;
    }
    return tokens;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Utilizare: " << argv[0] << " <fisier_sursa>\n";
        return 1;
    }

    AF identifiers;
    AF integers;
    AF reals;
    if (!identifiers.load("af_identificatori.txt") ||
        !integers.load("af_constante_intregi.txt") ||
        !reals.load("af_numere_reale.txt")) {
        return 1;
    }

    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Nu s-a putut deschide fisierul '" << argv[1] << "'.\n";
        return 1;
    }
    const string source((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());

    vector<string> errors;
    const vector<Token> tokens = tokenize(source, identifiers, integers, reals, errors);
    if (!errors.empty()) {
        for (const string& error : errors) std::cerr << error << "\n";
        return 2;
    }

    SymbolTable table;
    for (const Token& token : tokens) {
        if (token.atom == "ID" || token.atom == "CONST") table.insert(token.lexeme);
    }

    std::ofstream ts("TS.txt");
    for (size_t i = 0; i < table.size(); ++i) ts << table.at(i) << '\n';

    std::ofstream fip("FIP.txt");
    if (!fip) {
        std::cerr << "Nu s-a putut crea FIP.txt.\n";
        return 1;
    }
    fip << "Cod_Atom | Pozitie_TS\n---------------------\n";
    for (const Token& token : tokens) {
        const int positionInTable =
            token.atom == "ID" || token.atom == "CONST" ? table.find(token.lexeme) : -1;
        fip << COD_ATOM.at(token.atom) << ' '
             << (positionInTable == -1 ? "-" : std::to_string(positionInTable + 1)) << '\n';
    }

    std::cout << "Analiza lexicala s-a realizat cu succes!\n";
    std::cout << "Fisiere generate:\n  - TS.txt (" << table.size()
              << " simboluri)\n  - FIP.txt (" << tokens.size() << " atomi)\n";
    return 0;
}

%{
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdio>

using namespace std;

struct FIPEntry {
    int atomCode;
    int tsIndex; 
};

class SymbolTable {
private:
    vector<string> symbols;
public:
    int addOrGet(const string& sym) {
        auto it = lower_bound(symbols.begin(), symbols.end(), sym);
        if (it != symbols.end() && *it == sym) {
            return distance(symbols.begin(), it);
        }
        it = symbols.insert(it, sym);
        return distance(symbols.begin(), it);
    }

    int getIndex(const string& sym) const {
        auto it = lower_bound(symbols.begin(), symbols.end(), sym);
        if (it != symbols.end() && *it == sym) {
            return distance(symbols.begin(), it);
        }
        return -1;
    }

    void writeToFile(const string& filename) const {
        ofstream out(filename);
        out << "Index_TS\tSimbol\n";
        for (size_t i = 0; i < symbols.size(); ++i) {
            out << (i + 1) << "\t\t" << symbols[i] << "\n";
        }
        out.close();
    }
};

SymbolTable ts;
vector<pair<int, string>> rawTokens;
bool hasErrors = false;

void addToken(int code, const string& text = "") {
    rawTokens.push_back({code, text});
}
%}

%option noyywrap
%option yylineno

CIFRA       [0-9]
LITERA      [a-zA-Z]
ID          {LITERA}({LITERA}|{CIFRA}|_)*
CONST_INT   {CIFRA}+
CONST_REAL  {CIFRA}+\.{CIFRA}+
CONST_HEX   0[xX][0-9a-fA-F]+
CONST_BIN   0[bB][01]+
SPATII      [ \t\r\n]+

%%
"int"       { addToken(2); }
"float"     { addToken(3); }
"Punct"     { addToken(4); }
"citeste"   { addToken(5); }
"afiseaza"  { addToken(6); }
"if"        { addToken(7); }
"else"      { addToken(8); }
"while"     { addToken(9); }
"return"    { addToken(10); }
"="         { addToken(11); }
"+"         { addToken(12); }
"-"         { addToken(13); }
"*"         { addToken(14); }
"/"         { addToken(15); }
"%"         { addToken(16); }
"<"         { addToken(17); }
">"         { addToken(18); }
"<="        { addToken(19); }
">="        { addToken(20); }
"=="        { addToken(21); }
"!="        { addToken(22); }
"("         { addToken(23); }
")"         { addToken(24); }
"{"         { addToken(25); }
"}"         { addToken(26); }
";"         { addToken(27); }
","         { addToken(28); }
"catimp"    { addToken(29); }
"executa"   { addToken(30); }
"sfcattimp" { addToken(31); }

{CONST_REAL} {
    string val(yytext);
    ts.addOrGet(val);
    addToken(1, val);
}

{CONST_INT} {
    string val(yytext);
    ts.addOrGet(val);
    addToken(1, val);
}

{CONST_HEX} {
    string val(yytext);
    ts.addOrGet(val);
    addToken(1, val);
}

{CONST_BIN} {
    string val(yytext);
    ts.addOrGet(val);
    addToken(1, val);
}

{ID} {
    string id(yytext);
    if (id.length() > 250) {
        cerr << "Eroare lexicala la linia " << yylineno 
             << ": Identificatorul '" << id.substr(0, 20) 
             << "...' depaseste 250 de caractere!\n";
        hasErrors = true;
    } else {
        ts.addOrGet(id);
        addToken(0, id);
    }
}

{SPATII}    { /* ignore */ }

. {
    cerr << "Eroare lexicala la linia " << yylineno 
         << ": Caracter nerecunoscut '" << yytext << "'\n";
    hasErrors = true;
}

%%

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Utilizare: " << argv[0] << " <fisier_sursa.mlp>\n";
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        cerr << "Eroare: Nu se poate deschide fisierul '" << argv[1] << "'!\n";
        return 1;
    }

    yyin = file;
    
    yylex();
    
    fclose(file);

    if (hasErrors) {
        cerr << "Au fost detectate erori lexicale. Fisierele nu vor fi generate.\n";
        return 1;
    }

    vector<FIPEntry> fip;
    for (const auto& tok : rawTokens) {
        if (tok.first == 0 || tok.first == 1) {
            int idx = ts.getIndex(tok.second);
            fip.push_back({tok.first, idx});
        } else {
            fip.push_back({tok.first, -1});
        }
    }

    ofstream fipOut("FIP.txt");
    fipOut << "Cod_Atom | Pozitie_TS\n";
    fipOut << "---------------------\n";
    for (const auto& entry : fip) {
        fipOut << entry.atomCode << " ";
        if (entry.tsIndex == -1) {
            fipOut << "-\n";
        } else {
            fipOut << (entry.tsIndex + 1) << "\n";
        }
    }
    fipOut.close();

    ts.writeToFile("TS.txt");
    
    cout << "Analiza lexica a fost finalizata cu succes.\n";
    cout << "Au fost generate fisierele FIP.txt si TS.txt.\n";

    return 0;
}
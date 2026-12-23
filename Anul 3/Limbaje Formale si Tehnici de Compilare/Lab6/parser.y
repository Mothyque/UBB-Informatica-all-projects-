%{
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <set>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace std;

extern int yylex();
extern int yylineno;
extern FILE* yyin;

void yyerror(const char* s);

vector<string> declaredVars;
set<string> varSet;
stringstream codeBuf;
int tempCount = 0;

void addVar(const string& name) {
    if (!varSet.count(name)) {
        varSet.insert(name);
        declaredVars.push_back(name);
    }
}

string newTemp() {
    tempCount++;
    string t = "t" + to_string(tempCount);
    addVar(t);
    return t;
}

bool isNumber(const string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

string asmOperand(const string& op) {
    if (isNumber(op)) return op;
    return "dword [rel " + op + "]";
}
%}

%union {
    char* str;
}

%token <str> ID CONST
%token INT CITESTE AFISEAZA
%token ASSIGN

%type <str> expr_art termen factor

%start program

%%

program
    : lista_instr
    ;

lista_instr
    : instr lista_instr
    | instr
    ;

instr
    : decl
    | atr
    | instr_io
    ;

decl
    : INT ID ';' {
        addVar($2);
        free($2);
    }
    ;

atr
    : ID ASSIGN expr_art ';' {
        codeBuf << "    ; " << $1 << " <- " << $3 << "\n";
        codeBuf << "    mov eax, " << asmOperand($3) << "\n";
        codeBuf << "    mov dword [rel " << $1 << "], eax\n\n";
        free($1);
        free($3);
    }
    ;

instr_io
    : CITESTE ID ';' {
        codeBuf << "    ; citeste " << $2 << "\n";
        codeBuf << "    lea rcx, [rel fmt_in]\n";
        codeBuf << "    lea rdx, [rel " << $2 << "]\n";
        codeBuf << "    call scanf\n\n";
        free($2);
    }
    | AFISEAZA ID ';' {
        codeBuf << "    ; afiseaza " << $2 << "\n";
        codeBuf << "    lea rcx, [rel fmt_out]\n";
        codeBuf << "    mov edx, dword [rel " << $2 << "]\n";
        codeBuf << "    call printf\n\n";
        free($2);
    }
    ;

expr_art
    : expr_art '+' termen {
        string t = newTemp();
        codeBuf << "    mov eax, " << asmOperand($1) << "\n";
        codeBuf << "    add eax, " << asmOperand($3) << "\n";
        codeBuf << "    mov dword [rel " << t << "], eax\n";
        free($1);
        free($3);
        $$ = strdup(t.c_str());
    }
    | expr_art '-' termen {
        string t = newTemp();
        codeBuf << "    mov eax, " << asmOperand($1) << "\n";
        codeBuf << "    sub eax, " << asmOperand($3) << "\n";
        codeBuf << "    mov dword [rel " << t << "], eax\n";
        free($1);
        free($3);
        $$ = strdup(t.c_str());
    }
    | termen {
        $$ = $1;
    }
    ;

termen
    : termen '*' factor {
        string t = newTemp();
        codeBuf << "    mov eax, " << asmOperand($1) << "\n";
        codeBuf << "    imul eax, " << asmOperand($3) << "\n";
        codeBuf << "    mov dword [rel " << t << "], eax\n";
        free($1);
        free($3);
        $$ = strdup(t.c_str());
    }
    | factor {
        $$ = $1;
    }
    ;

factor
    : '(' expr_art ')' {
        $$ = $2;
    }
    | ID {
        $$ = $1;
    }
    | CONST {
        $$ = $1;
    }
    ;

%%

void yyerror(const char* s) {
    cerr << "Eroare sintactica la linia " << yylineno << ": " << s << "\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Utilizare: " << argv[0] << " <fisier_sursa> [fisier_iesire.asm]\n";
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        cerr << "Eroare: Nu se poate deschide fisierul '" << argv[1] << "'!\n";
        return 1;
    }

    string outFile = (argc >= 3) ? argv[2] : "output.asm";
    yyin = file;

    if (yyparse() == 0) {
        ofstream asmOut(outFile);
        asmOut << "extern printf\n";
        asmOut << "extern scanf\n";
        asmOut << "global main\n\n";

        asmOut << "section .data\n";
        asmOut << "    fmt_in  db \"%d\", 0\n";
        asmOut << "    fmt_out db \"%d\", 10, 0\n";
        for (const string& v : declaredVars) {
            asmOut << "    " << v << " dd 0\n";
        }

        asmOut << "\nsection .text\n";
        asmOut << "main:\n";
        asmOut << "    sub rsp, 40\n\n";
        asmOut << codeBuf.str();
        asmOut << "    xor eax, eax\n";
        asmOut << "    add rsp, 40\n";
        asmOut << "    ret\n";
        asmOut.close();

        cout << "Programul este CORECT! Codul ASM a fost generat in '" << outFile << "'.\n";
    } else {
        cout << "Analiza sintactica s-a incheiat cu ERORI. Fisierul ASM nu a fost generat.\n";
    }

    fclose(file);
    return 0;
}
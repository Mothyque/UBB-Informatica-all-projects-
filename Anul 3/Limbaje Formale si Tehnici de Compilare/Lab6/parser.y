%{
#include <iostream>
#include <cstdio>
#include <cstdlib>

using namespace std;

extern int yylex();
extern int yylineno;
extern FILE* yyin;

void yyerror(const char* s);
%}

%token ID CONST
%token INT CITESTE AFISEAZA
%token ASSIGN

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
    : INT ID ';'
    ;

atr
    : ID ASSIGN expr_art ';'
    ;

instr_io
    : CITESTE ID ';'
    | AFISEAZA ID ';'
    ;

expr_art
    : expr_art '+' termen
    | expr_art '-' termen
    | termen
    ;

termen
    : termen '*' factor
    | factor
    ;

factor
    : '(' expr_art ')'
    | ID
    | CONST
    ;

%%

void yyerror(const char* s) {
    cerr << "Eroare sintactica la linia " << yylineno << ": " << s << "\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Utilizare: " << argv[0] << " <fisier_sursa>\n";
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        cerr << "Eroare: Nu se poate deschide fisierul '" << argv[1] << "'!\n";
        return 1;
    }

    yyin = file;

    if (yyparse() == 0) {
        cout << "Programul este CORECT din punct de vedere sintactic!\n";
    } else {
        cout << "Analiza sintactica s-a incheiat cu ERORI.\n";
    }

    fclose(file);
    return 0;
}
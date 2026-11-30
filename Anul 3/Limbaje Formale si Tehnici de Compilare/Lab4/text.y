%{
#include <iostream>
#include <cstdio>

using namespace std;

extern int yylex();
extern FILE* yyin;
void yyerror(const char* s) { cerr << s << "\n"; }

int total_cuvinte = 0;
int aparitii_formal = 0;
%}

%token ADJ_FORMAL CUVANT
%start text

%%

text
    : 
    | text element
    ;

element
    : ADJ_FORMAL { total_cuvinte++; aparitii_formal++; }
    | CUVANT     { total_cuvinte++; }
    ;

%%

int main(int argc, char* argv[]) {
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
    }
    yyparse();
    cout << "Numar total cuvinte: " << total_cuvinte << "\n";
    cout << "Aparitii 'formal': " << aparitii_formal << "\n";
    return 0;
}
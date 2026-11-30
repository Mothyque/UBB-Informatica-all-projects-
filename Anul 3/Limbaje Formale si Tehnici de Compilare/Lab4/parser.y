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
%token INT FLOAT PUNCT STRUCT
%token CITESTE AFISEAZA IF ELSE WHILE RETURN
%token EQ NEQ LE GE

%left '+' '-'
%left '*' '/' '%'

%start program

%%

program
    : decl_struct function
    | function
    ;

decl_struct
    : STRUCT PUNCT '{' FLOAT ID ';' FLOAT ID ';' '}'
    | STRUCT PUNCT '{' FLOAT ID ';' FLOAT ID ';' '}' ';'
    ;

function
    : antet corp
    ;

antet
    : tip ID '(' lista_decl ')'
    | tip ID '(' ')'
    ;

/* <tip> ::= int | float | Punct */
tip
    : INT
    | FLOAT
    | PUNCT
    ;

lista_decl
    : decl_param ',' lista_decl
    | decl_param
    ;

decl_param
    : tip ID
    ;

corp
    : '{' instr_comp '}'
    ;

instr_comp
    : instr instr_comp
    | instr
    ;

instr
    : decl
    | atr
    | instr_io
    | instr_if
    | instr_cicl
    | instr_return
    ;

decl
    : tip ID ';'
    | tip ID '=' expr_art ';'
    ;

atr
    : ID '=' expr_art ';'
    ;

instr_io
    : CITESTE ID ';'
    | AFISEAZA expr_art ';'
    ;

instr_if
    : IF '(' cond ')' corp
    | IF '(' cond ')' corp ELSE corp
    ;

instr_cicl
    : WHILE '(' cond ')' corp
    ;

instr_return
    : RETURN expr_art ';'
    ;

cond
    : expr_art op_rel expr_art
    | expr_art
    ;

op_rel
    : NEQ
    | EQ
    | '<'
    | '>'
    | LE
    | GE
    ;

expr_art
    : expr_art '+' expr_art
    | expr_art '-' expr_art
    | expr_art '*' expr_art
    | expr_art '/' expr_art
    | expr_art '%' expr_art
    | '(' expr_art ')'
    | ID
    | CONST
    ;

%%

void yyerror(const char* s) {
    cerr << "Eroare sintactica la linia " << yylineno << ": " << s << "\n";
}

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

    if (yyparse() == 0) {
        cout << "Programul este CORECT din punct de vedere sintactic!\n";
    } else {
        cout << "Analiza sintactica s-a incheiat cu ERORI.\n";
    }

    fclose(file);
    return 0;
}
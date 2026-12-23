%{
#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include "parser.tab.hpp"

using namespace std;
%}

%option noyywrap
%option yylineno

CIFRA       [0-9]
LITERA      [a-zA-Z_]
ID          {LITERA}({LITERA}|{CIFRA})*
CONST_INT   {CIFRA}+
SPATII      [ \t\r\n]+

%%

"//".*      { }

"int"       { return INT; }
"citeste"   { return CITESTE; }
"afiseaza"  { return AFISEAZA; }

"<-"        { return ASSIGN; }

"+"         { return '+'; }
"-"         { return '-'; }
"*"         { return '*'; }
"("         { return '('; }
")"         { return ')'; }
";"         { return ';'; }

{CONST_INT} {
    yylval.str = strdup(yytext);
    return CONST;
}

{ID} {
    if (string(yytext).length() > 250) {
        cerr << "Eroare lexicala la linia " << yylineno 
             << ": Identificatorul depaseste 250 de caractere!\n";
        exit(1);
    }
    yylval.str = strdup(yytext);
    return ID;
}

{SPATII}    { }

. {
    cerr << "Eroare lexicala la linia " << yylineno 
         << ": Caracter necunoscut '" << yytext << "'\n";
    exit(1);
}

%%
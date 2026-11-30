%{
#include <iostream>
#include <string>
#include <cstdlib>
#include "parser.tab.hpp"

using namespace std;
%}

%option noyywrap
%option yylineno

CIFRA       [0-9]
LITERA      [a-zA-Z_]
ID          {LITERA}({LITERA}|{CIFRA})*
CONST_REAL  [+-]?{CIFRA}+\.{CIFRA}*
CONST_INT   [+-]?{CIFRA}+
SPATII      [ \t\r\n]+

%%

"//".*      { /* ignore */ }

"int"       { return INT; }
"float"     { return FLOAT; }
"Punct"     { return PUNCT; }
"struct"    { return STRUCT; }
"citeste"   { return CITESTE; }
"afiseaza"  { return AFISEAZA; }
"if"        { return IF; }
"else"      { return ELSE; }
"while"     { return WHILE; }
"return"    { return RETURN; }
"=="        { return EQ; }
"!="        { return NEQ; }
"<="        { return LE; }
">="        { return GE; }
"="         { return '='; }
"+"         { return '+'; }
"-"         { return '-'; }
"*"         { return '*'; }
"/"         { return '/'; }
"%"         { return '%'; }
"<"         { return '<'; }
">"         { return '>'; }
"("         { return '('; }
")"         { return ')'; }
"{"         { return '{'; }
"}"         { return '}'; }
";"         { return ';'; }
","         { return ','; }

{CONST_REAL} { return CONST; }
{CONST_INT}  { return CONST; }

{ID} {
    if (string(yytext).length() > 250) {
        cerr << "Eroare lexicala la linia " << yylineno 
             << ": Identificatorul depaseste 250 de caractere!\n";
        exit(1);
    }
    return ID;
}

{SPATII}    { /* ignore */ }

. {
    cerr << "Eroare lexicala la linia " << yylineno 
         << ": Caracter necunoscut '" << yytext << "'\n";
    exit(1);
}

%%
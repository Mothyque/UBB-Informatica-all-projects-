%{
#include "text.tab.hpp"
%}

%option noyywrap

%%

"formal"("a"|"i"|"e"|"ul"|"ului"|"ei"|"ii"|"ilor"|"ele")?  { return ADJ_FORMAL; }
[a-z]+                                                     { return CUVANT; }
[ \t\r\n.,;:!?]+                                           { /* ignore */ }
.                                                          { /* ignore */ }

%%
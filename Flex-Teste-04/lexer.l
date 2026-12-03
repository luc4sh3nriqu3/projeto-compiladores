
%{
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "parser.tab.h"

int count_line = 1;
%}

%option noyywrap
%option noinput nounput

%x COMMENT

DIGITO [0-9]
LETRA [a-zA-Z]

%%

"/*"            { BEGIN(COMMENT); }
<COMMENT>"*/"   { BEGIN(INITIAL); }
<COMMENT>\r\n   { count_line++; }
<COMMENT>[\r\n] { count_line++; }
<COMMENT>.      { }
<COMMENT><<EOF>> {
    fprintf(stderr, "ERRO LÉXICO: /* LINHA: %d\n", count_line);
    return ERR;
}

"if"        { return IF; }
"else"      { return ELSE; }
"int"       { return INT; }
"return"    { return RET; }
"void"      { return VOID; }
"while"     { return WHILE; }

{LETRA}({LETRA}|{DIGITO})* {
    yylval.id.name = strdup(yytext);

    if (yylval.id.name == NULL) {
        fprintf(stderr, "Erro: falha ao alocar memoria.\n");
        exit(EXIT_FAILURE);
    }

    yylval.id.line = count_line;

    return ID;
}

{DIGITO}+ {
    yylval.num = atoi(yytext);
    return NUM;
}

"<="        { return MINE; }
">="        { return MAJE; }
"=="        { return EQUAL; }
"!="        { return DIFF; }
"+"         { return SUM; }
"-"         { return MINUS; }
"*"         { return MULT; }
"/"         { return DIV; }
"<"         { return MINOR; }
">"         { return MAJOR; }
"="         { return ATR; }
";"         { return EOL; }
","         { return COMMA; }
"{"         { return OPENCOL; }
"}"         { return CLOSECOL; }
"["         { return OPENKEY; }
"]"         { return CLOSEKEY; }
"("         { return OPENPAR; }
")"         { return CLOSEPAR; }

\r\n        { count_line++; }
\n          { count_line++; }
\r          { count_line++; }

[ \t]+      { }

. {
    fprintf(stderr, "ERRO LÉXICO: %s LINHA: %d\n",
            yytext, count_line);
    return ERR;
}

<<EOF>>     { return FIM; }

%%

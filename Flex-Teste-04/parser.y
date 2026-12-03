
%{
#include <stdio.h>
#include <stdlib.h>

int yylex(void);
void yyerror(const char *s);

extern int count_line;
extern char *yytext;
extern FILE *yyin;
%}

/* Tipos de valores transmitidos pelo lexer */
%union {
    char *str;
    int num;
}

/* Tokens */
%token FIM 0
%token IF ELSE INT RET VOID WHILE

%token <str> ID
%token <num> NUM

%token SUM MINUS MULT DIV
%token MINOR MINE MAJOR MAJE EQUAL DIFF ATR

%token EOL COMMA
%token OPENCOL CLOSECOL OPENKEY CLOSEKEY OPENPAR CLOSEPAR
%token ERR

/* Precedência do ELSE */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%start programa

%%

programa
    : declaracao_lista
    ;

declaracao_lista
    : declaracao_lista declaracao
    | declaracao
    ;

declaracao
    : var_declaracao
    | fun_declaracao
    ;

var_declaracao
    : tipo_especificador ID EOL
    | tipo_especificador ID OPENKEY NUM CLOSEKEY EOL
    ;

tipo_especificador
    : INT
    | VOID
    ;

fun_declaracao
    : tipo_especificador ID OPENPAR params CLOSEPAR composto_decl
    ;

params
    : param_lista
    | VOID
    ;

param_lista
    : param_lista COMMA param
    | param
    ;

param
    : tipo_especificador ID
    | tipo_especificador ID OPENKEY CLOSEKEY
    ;

composto_decl
    : OPENCOL local_declaracoes statement_lista CLOSECOL
    ;

local_declaracoes
    : local_declaracoes var_declaracao
    | /* vazio */
    ;

statement_lista
    : statement_lista statement
    | /* vazio */
    ;

statement
    : expressao_decl
    | composto_decl
    | selecao_decl
    | iteracao_decl
    | retorno_decl
    ;

expressao_decl
    : expressao EOL
    | EOL
    ;

selecao_decl
    : IF OPENPAR expressao CLOSEPAR statement %prec LOWER_THAN_ELSE
    | IF OPENPAR expressao CLOSEPAR statement ELSE statement
    ;

iteracao_decl
    : WHILE OPENPAR expressao CLOSEPAR statement
    ;

retorno_decl
    : RET EOL
    | RET expressao EOL
    ;

expressao
    : var ATR expressao
    | simples_expressao
    ;

var
    : ID
    | ID OPENKEY expressao CLOSEKEY
    ;

simples_expressao
    : soma_expressao relacional soma_expressao
    | soma_expressao
    ;

relacional
    : MINE
    | MINOR
    | MAJE
    | MAJOR
    | EQUAL
    | DIFF
    ;

soma_expressao
    : soma_expressao soma termo
    | termo
    ;

soma
    : SUM
    | MINUS
    ;

termo
    : termo mult fator
    | fator
    ;

mult
    : MULT
    | DIV
    ;

fator
    : OPENPAR expressao CLOSEPAR
    | var
    | ativacao
    | NUM
    ;

ativacao
    : ID OPENPAR args CLOSEPAR
    ;

args
    : arg_lista
    | /* vazio */
    ;

arg_lista
    : arg_lista COMMA expressao
    | expressao
    ;

%%

void yyerror(const char *s)
{
    (void)s;

    if (yychar == ERR)
        return;

    fprintf(stderr,
            "ERRO SINTÁTICO: %s LINHA: %d\n",
            yytext, count_line);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Uso: %s entrada.txt\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");

    if (yyin == NULL) {
        perror("Erro ao abrir arquivo de entrada");
        return 1;
    }

    int resultado = yyparse();

    if (resultado == 0) {
        printf("Programa sintaticamente correto!\n");
    } else {
        printf("Programa possui erros sintaticos.\n");
    }

    fclose(yyin);

    return resultado;
}

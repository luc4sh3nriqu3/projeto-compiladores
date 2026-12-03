
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"

int yylex(void);
void yyerror(const char *s);

extern int count_line;
extern char *yytext;
extern FILE *yyin;

/* Escopo atual */
char current_scope[MAX_SCOPE] = "global";

/* Contador de erros semanticos */
int semantic_errors = 0;

/* Registra um erro semantico */
void semantic_error(const char *identifier, int line)
{
    fprintf(stderr,
            "ERRO SEMÂNTICO: %s LINHA: %d\n",
            identifier,
            line);

    semantic_errors++;
}

/* Procura no escopo atual e depois no global */
Symbol* lookup_visible_symbol(const char *name)
{
    Symbol *symbol;

    symbol = lookup_symbol(name, current_scope);

    if (symbol != NULL)
        return symbol;

    if (strcmp(current_scope, "global") != 0)
        return lookup_symbol(name, "global");

    return NULL;
}

/* Verifica se uma variavel foi declarada */
void check_variable(const char *name, int line)
{
    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION)
        semantic_error(name, line);
}

/* Verifica se uma funcao foi declarada */
void check_function(const char *name, int line)
{
    Symbol *symbol = lookup_symbol(name, "global");

    /* Funcoes predefinidas */
    if (strcmp(name, "input") == 0 ||
        strcmp(name, "output") == 0 ||
        strcmp(name, "main") == 0)
        return;

    if (symbol == NULL || symbol->type != TYPE_FUNCTION)
        semantic_error(name, line);
}

void check_function_call(const char *name, int line, int arg_count)
{
    /* Funcao predefinida input() */
    if (strcmp(name, "input") == 0) {
        if (arg_count != 0)
            semantic_error(name, line);

        return;
    }

    /* Funcao predefinida output() */
    if (strcmp(name, "output") == 0) {
        if (arg_count != 1)
            semantic_error(name, line);

        return;
    }

    /* Excecao prevista para main */
    if (strcmp(name, "main") == 0)
        return;

    Symbol *symbol = lookup_symbol(name, "global");

    if (symbol == NULL || symbol->type != TYPE_FUNCTION) {
        semantic_error(name, line);
        return;
    }

    /* Verifica quantidade de argumentos */
    if (arg_count != symbol->param_count) {
        semantic_error(name, line);
    }
}

%}

/* Valores transmitidos pelo lexer */
%union {
    struct {
        char *name;
        int line;
    } id;

    int num;
    int type;
}

/* Tokens */
%token FIM 0
%token IF ELSE INT RET VOID WHILE

%token <id> ID
%token <num> NUM

%token SUM MINUS MULT DIV
%token MINOR MINE MAJOR MAJE EQUAL DIFF ATR

%token EOL COMMA
%token OPENCOL CLOSECOL OPENKEY CLOSEKEY OPENPAR CLOSEPAR
%token ERR

%type <type> tipo_especificador
%type <num> args arg_lista

/* Precedencia do ELSE */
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
      {
          if (!insert_symbol(
                  $2.name,
                  (SymbolType)$1,
                  current_scope,
                  0,
                  0,
                  $2.line,
                  0))
          {
              semantic_error($2.name, $2.line);
          }

          free($2.name);
      }

    | tipo_especificador ID OPENKEY NUM CLOSEKEY EOL
      {
          if (!insert_symbol(
                  $2.name,
                  (SymbolType)$1,
                  current_scope,
                  1,
                  $4,
                  $2.line,
                  0))
          {
              semantic_error($2.name, $2.line);
          }

          free($2.name);
      }
    ;

tipo_especificador
    : INT
      {
          $$ = TYPE_INT;
      }

    | VOID
      {
          $$ = TYPE_VOID;
      }
    ;

fun_declaracao
    : tipo_especificador ID
      {
          if (!insert_symbol(
                  $2.name,
                  TYPE_FUNCTION,
                  "global",
                  0,
                  0,
                  $2.line,
                  0))
          {
              semantic_error($2.name, $2.line);
          }

          snprintf(current_scope, MAX_SCOPE, "%s", $2.name);

          free($2.name);
      }
      OPENPAR params CLOSEPAR composto_decl
      {
          strcpy(current_scope, "global");
      }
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
      {
          if (!insert_symbol(
                  $2.name,
                  (SymbolType)$1,
                  current_scope,
                  0,
                  0,
                  $2.line,
                  0))
          {
              semantic_error($2.name, $2.line);
          }
          else
          {
              Symbol *function =
                  lookup_symbol(current_scope, "global");

              if (function != NULL)
                  function->param_count++;
          }

          free($2.name);
      }

    | tipo_especificador ID OPENKEY CLOSEKEY
      {
          if (!insert_symbol(
                  $2.name,
                  (SymbolType)$1,
                  current_scope,
                  1,
                  -1,
                  $2.line,
                  0))
          {
              semantic_error($2.name, $2.line);
          }
          else
          {
              Symbol *function =
                  lookup_symbol(current_scope, "global");

              if (function != NULL)
                  function->param_count++;
          }

          free($2.name);
      }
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
      {
          check_variable($1.name, $1.line);
          free($1.name);
      }

    | ID OPENKEY expressao CLOSEKEY
      {
          check_variable($1.name, $1.line);
          free($1.name);
      }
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
      {
          check_function_call($1.name, $1.line, $3);
          free($1.name);
      }
    ;

args
    : arg_lista
      {
          $$ = $1;
      }
    | /* vazio */
      {
          $$ = 0;
      }
    ;

arg_lista
    : arg_lista COMMA expressao
      {
          $$ = $1 + 1;
      }
    | expressao
      {
          $$ = 1;
      }
    ;
    
%%

void yyerror(const char *s)
{
    (void)s;

    if (yychar == ERR)
        return;

    fprintf(stderr,
            "ERRO SINTÁTICO: %s LINHA: %d\n",
            yytext,
            count_line);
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
        printf("\nPrograma sintaticamente correto!\n");

        print_symbol_table();

        if (semantic_errors > 0) {
            printf("Programa possui erros semanticos.\n");
        }
        else {
            printf("Nenhum erro semantico de declaracao encontrado.\n");
        }
    }
    else {
        printf("\nPrograma possui erros sintaticos.\n");
    }

    fclose(yyin);

    free_symbol_table();

    return resultado;
}

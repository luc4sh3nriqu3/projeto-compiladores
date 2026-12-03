
%code requires {
    #include "symbol_table.h"
}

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

/* Controle da funcao atual */
int current_function_registered = 0;
SymbolType current_function_return_type = TYPE_VOID;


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


/* Verifica se uma expressao e um inteiro escalar */
void check_int_scalar(ExprInfo expr, const char *identifier)
{
    if (expr.type != TYPE_INT || expr.is_array) {
        semantic_error(identifier, expr.line);
    }
}


/* Verifica return sem expressao */
void check_empty_return(int line)
{
    if (current_function_return_type != TYPE_VOID) {
        semantic_error("return", line);
    }
}


/* Verifica return com expressao */
void check_value_return(ExprInfo expr)
{
    if (current_function_return_type == TYPE_VOID) {
        semantic_error("return", expr.line);
        return;
    }

    check_int_scalar(expr, "return");
}


/* Obtém as informacoes de uma variavel */
ExprInfo resolve_variable(const char *name, int line)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;

    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    result.type = symbol->type;
    result.is_array = symbol->is_array;

    return result;
}


/* Verifica acesso a um vetor */
ExprInfo resolve_array_access(
    const char *name,
    int line,
    ExprInfo index
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;

    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    if (!symbol->is_array) {
        semantic_error(name, line);
    }

    check_int_scalar(index, name);

    result.type = symbol->type;

    return result;
}


/* Verifica uma chamada de funcao */
ExprInfo check_function_call(
    const char *name,
    int line,
    ArgList args
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;

    /* Funcao predefinida input() */
    if (strcmp(name, "input") == 0) {

        if (args.count != 0)
            semantic_error(name, line);

        result.type = TYPE_INT;

        return result;
    }

    /* Funcao predefinida output() */
    if (strcmp(name, "output") == 0) {

        if (args.count != 1) {
            semantic_error(name, line);
        }

        if (args.count > 0) {
            check_int_scalar(args.items[0], name);
        }

        result.type = TYPE_VOID;

        return result;
    }

    /* Excecao prevista para main() */
    if (strcmp(name, "main") == 0) {

        if (args.count != 0)
            semantic_error(name, line);

        result.type = TYPE_VOID;

        return result;
    }

    Symbol *function = lookup_symbol(name, "global");

    if (function == NULL ||
        function->type != TYPE_FUNCTION) {

        semantic_error(name, line);
        return result;
    }

    /* Verifica a quantidade de argumentos */
    if (args.count != function->param_count) {
        semantic_error(name, line);
    }

    /* Verifica os tipos dos argumentos */
    int limit = args.count;

    if (limit > function->param_count)
        limit = function->param_count;

    if (limit > MAX_PARAMS)
        limit = MAX_PARAMS;

    for (int i = 0; i < limit; i++) {

        if (args.items[i].type != function->param_types[i] ||
            args.items[i].is_array != function->param_is_array[i]) {

            semantic_error(name, line);
        }
    }

    result.type = function->return_type;

    return result;
}

%}


/* Valores semanticos */
%union {
    struct {
        char *name;
        int line;
    } id;

    int num;
    int type;

    ExprInfo expr;
    ArgList args;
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


/* Tipos dos nao terminais */
%type <type> tipo_especificador

%type <expr> expressao
%type <expr> var
%type <expr> simples_expressao
%type <expr> soma_expressao
%type <expr> termo
%type <expr> fator
%type <expr> ativacao

%type <args> args
%type <args> arg_lista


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
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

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
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          if ($4 <= 0)
              semantic_error($2.name, $2.line);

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
          current_function_registered =
              insert_symbol(
                  $2.name,
                  TYPE_FUNCTION,
                  "global",
                  0,
                  0,
                  $2.line,
                  0
              );

          current_function_return_type = (SymbolType)$1;

          if (!current_function_registered) {
              semantic_error($2.name, $2.line);
          }
          else {
              set_function_return_type(
                  $2.name,
                  (SymbolType)$1
              );
          }

          snprintf(
              current_scope,
              MAX_SCOPE,
              "%s",
              $2.name
          );

          free($2.name);
      }
      OPENPAR params CLOSEPAR composto_decl
      {
          strcpy(current_scope, "global");

          current_function_registered = 0;
          current_function_return_type = TYPE_VOID;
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
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          int inserted = insert_symbol(
              $2.name,
              (SymbolType)$1,
              current_scope,
              0,
              0,
              $2.line,
              0
          );

          if (!inserted) {
              semantic_error($2.name, $2.line);
          }

          if (current_function_registered && inserted) {
              add_function_param(
                  current_scope,
                  (SymbolType)$1,
                  0
              );
          }

          free($2.name);
      }

    | tipo_especificador ID OPENKEY CLOSEKEY
      {
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          int inserted = insert_symbol(
              $2.name,
              (SymbolType)$1,
              current_scope,
              1,
              -1,
              $2.line,
              0
          );

          if (!inserted) {
              semantic_error($2.name, $2.line);
          }

          if (current_function_registered && inserted) {
              add_function_param(
                  current_scope,
                  (SymbolType)$1,
                  1
              );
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
      {
          check_int_scalar($3, "if");
      }

    | IF OPENPAR expressao CLOSEPAR statement ELSE statement
      {
          check_int_scalar($3, "if");
      }
    ;


iteracao_decl
    : WHILE OPENPAR expressao CLOSEPAR statement
      {
          check_int_scalar($3, "while");
      }
    ;


retorno_decl
    : RET EOL
      {
          check_empty_return(count_line);
      }

    | RET expressao EOL
      {
          check_value_return($2);
      }
    ;


expressao
    : var ATR expressao
      {
          check_int_scalar($1, "atribuicao");
          check_int_scalar($3, "atribuicao");

          $$.type = TYPE_INT;
          $$.is_array = 0;
          $$.line = $1.line;
      }

    | simples_expressao
      {
          $$ = $1;
      }
    ;


var
    : ID
      {
          $$ = resolve_variable($1.name, $1.line);

          free($1.name);
      }

    | ID OPENKEY expressao CLOSEKEY
      {
          $$ = resolve_array_access(
              $1.name,
              $1.line,
              $3
          );

          free($1.name);
      }
    ;


simples_expressao
    : soma_expressao relacional soma_expressao
      {
          check_int_scalar($1, "expressao");
          check_int_scalar($3, "expressao");

          $$.type = TYPE_INT;
          $$.is_array = 0;
          $$.line = $1.line;
      }

    | soma_expressao
      {
          $$ = $1;
      }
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
      {
          check_int_scalar($1, "operacao");
          check_int_scalar($3, "operacao");

          $$.type = TYPE_INT;
          $$.is_array = 0;
          $$.line = $1.line;
      }

    | termo
      {
          $$ = $1;
      }
    ;


soma
    : SUM
    | MINUS
    ;


termo
    : termo mult fator
      {
          check_int_scalar($1, "operacao");
          check_int_scalar($3, "operacao");

          $$.type = TYPE_INT;
          $$.is_array = 0;
          $$.line = $1.line;
      }

    | fator
      {
          $$ = $1;
      }
    ;


mult
    : MULT
    | DIV
    ;


fator
    : OPENPAR expressao CLOSEPAR
      {
          $$ = $2;
      }

    | var
      {
          $$ = $1;
      }

    | ativacao
      {
          $$ = $1;
      }

    | NUM
      {
          $$.type = TYPE_INT;
          $$.is_array = 0;
          $$.line = count_line;
      }
    ;


ativacao
    : ID OPENPAR args CLOSEPAR
      {
          $$ = check_function_call(
              $1.name,
              $1.line,
              $3
          );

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
          $$.count = 0;
      }
    ;


arg_lista
    : arg_lista COMMA expressao
      {
          $$ = $1;

          if ($$.count < MAX_PARAMS) {
              $$.items[$$.count] = $3;
          }

          $$.count++;
      }

    | expressao
      {
          $$.count = 1;
          $$.items[0] = $1;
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
            printf("Nenhum erro semantico encontrado.\n");
        }
    }
    else {
        printf("\nPrograma possui erros sintaticos.\n");
    }

    fclose(yyin);

    free_symbol_table();

    return resultado;
}

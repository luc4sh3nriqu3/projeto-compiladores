
%code requires {
    #include "symbol_table.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"
#include "ir.h"

int yylex(void);
void yyerror(const char *s);

extern int count_line;
extern char *yytext;
extern FILE *yyin;

char current_scope[MAX_SCOPE] = "global";

int semantic_errors = 0;

int current_function_registered = 0;
SymbolType current_function_return_type = TYPE_VOID;

char current_function_name[MAX_NAME] = "";
int current_function_line = 0;

ASTNode *syntax_tree = NULL;


/* Cria um nó com nome formatado */
static ASTNode* create_named_node(
    const char *prefix,
    const char *name,
    int line
)
{
    char label[MAX_NAME * 2];

    snprintf(label, sizeof(label), "%s%s", prefix, name);

    return ast_create(label, line);
}


/* Adiciona um filho a um nó */
static void add_node(ASTNode *parent, ASTNode *child)
{
    if (parent != NULL && child != NULL)
        ast_add_child(parent, child);
}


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
    if (expr.type != TYPE_INT || expr.is_array)
        semantic_error(identifier, expr.line);
}


/* Verifica return sem expressao */
void check_empty_return(int line)
{
    if (current_function_return_type != TYPE_VOID)
        semantic_error("return", line);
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
    result.ast = create_named_node("Variavel: ", name, line);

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

    result.ast = create_named_node("Acesso ao vetor: ", name, line);
    add_node(result.ast, index.ast);

    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    if (!symbol->is_array)
        semantic_error(name, line);

    check_int_scalar(index, name);

    result.type = symbol->type;

    return result;
}


/* Cria uma expressao binaria */
ExprInfo create_binary_expression(
    const char *operator,
    ExprInfo left,
    ExprInfo right
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = left.line;

    result.ast = ast_create(operator, result.line);

    add_node(result.ast, left.ast);
    add_node(result.ast, right.ast);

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

    result.ast = create_named_node("Chamada de funcao: ", name, line);
    add_node(result.ast, args.ast);

    /* Funcao predefinida input() */
    if (strcmp(name, "input") == 0) {
        if (args.count != 0)
            semantic_error(name, line);

        result.type = TYPE_INT;
        return result;
    }

    /* Funcao predefinida output() */
    if (strcmp(name, "output") == 0) {
        if (args.count != 1)
            semantic_error(name, line);

        if (args.count > 0)
            check_int_scalar(args.items[0], name);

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

    if (function == NULL || function->type != TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    if (args.count != function->param_count)
        semantic_error(name, line);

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

    char *text;

    ExprInfo expr;
    ArgList args;

    ASTNode *node;

    /* No representa apenas o no da AST:
       tambem informa se o comando garante retorno. */
    struct {
        ASTNode *node;
        int guarantees_return;
    } stmt;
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

%type <expr> expressao var simples_expressao
%type <expr> soma_expressao termo fator ativacao

%type <args> args arg_lista

%type <node> declaracao_lista declaracao
%type <node> var_declaracao fun_declaracao
%type <node> params param_lista param
%type <node> local_declaracoes

%type <stmt> composto_decl statement_lista statement
%type <stmt> expressao_decl selecao_decl
%type <stmt> iteracao_decl retorno_decl

%type <text> relacional soma mult

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%start programa

%%


programa
    : declaracao_lista
      {
          syntax_tree = ast_create("Programa", 1);
          add_node(syntax_tree, $1);
      }
    ;


declaracao_lista
    : declaracao_lista declaracao
      {
          $$ = $1;
          add_node($$, $2);
      }
    | declaracao
      {
          $$ = ast_create("Declaracoes", 1);
          add_node($$, $1);
      }
    ;


declaracao
    : var_declaracao
      {
          $$ = $1;
      }
    | fun_declaracao
      {
          $$ = $1;
      }
    ;


var_declaracao
    : tipo_especificador ID EOL
      {
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          if (!insert_symbol(
                  $2.name, (SymbolType)$1, current_scope,
                  0, 0, $2.line, 0))
              semantic_error($2.name, $2.line);

          $$ = create_named_node("Variavel: ", $2.name, $2.line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)$1));

          add_node($$, ast_create(type_label, $2.line));

          free($2.name);
      }
    | tipo_especificador ID OPENKEY NUM CLOSEKEY EOL
      {
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          if ($4 <= 0)
              semantic_error($2.name, $2.line);

          if (!insert_symbol(
                  $2.name, (SymbolType)$1, current_scope,
                  1, $4, $2.line, 0))
              semantic_error($2.name, $2.line);

          $$ = create_named_node("Vetor: ", $2.name, $2.line);

          char type_label[40];
          char size_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)$1));

          snprintf(size_label, sizeof(size_label),
                   "Tamanho: %d", $4);

          add_node($$, ast_create(type_label, $2.line));
          add_node($$, ast_create(size_label, $2.line));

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
                  $2.name, TYPE_FUNCTION, "global",
                  0, 0, $2.line, 0
              );

          current_function_return_type = (SymbolType)$1;

          snprintf(current_function_name,
                   sizeof(current_function_name),
                   "%s", $2.name);

          current_function_line = $2.line;

          if (!current_function_registered)
              semantic_error($2.name, $2.line);
          else
              set_function_return_type($2.name, (SymbolType)$1);

          snprintf(current_scope, MAX_SCOPE, "%s", $2.name);

          $<node>$ = create_named_node("Funcao: ", $2.name, $2.line);

          char return_label[40];

          snprintf(return_label, sizeof(return_label),
                   "Retorno: %s", get_type_name((SymbolType)$1));

          add_node($<node>$, ast_create(return_label, $2.line));

          free($2.name);
      }
      OPENPAR params CLOSEPAR composto_decl
      {
          $$ = $<node>3;

          add_node($$, $5);
          add_node($$, $7.node);

          /* Funcao int precisa garantir um retorno em todos
             os caminhos possiveis de execucao. */
          if (current_function_registered &&
              current_function_return_type == TYPE_INT &&
              !$7.guarantees_return) {

              semantic_error(
                  current_function_name,
                  current_function_line
              );
          }

          strcpy(current_scope, "global");

          current_function_registered = 0;
          current_function_return_type = TYPE_VOID;
          current_function_name[0] = '\0';
          current_function_line = 0;
      }
    ;


params
    : param_lista
      {
          $$ = $1;
      }
    | VOID
      {
          $$ = ast_create("Parametros: void", 0);
      }
    ;


param_lista
    : param_lista COMMA param
      {
          $$ = $1;
          add_node($$, $3);
      }
    | param
      {
          $$ = ast_create("Parametros", 0);
          add_node($$, $1);
      }
    ;


param
    : tipo_especificador ID
      {
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          int inserted = insert_symbol(
              $2.name, (SymbolType)$1, current_scope,
              0, 0, $2.line, 0
          );

          if (!inserted)
              semantic_error($2.name, $2.line);

          if (current_function_registered && inserted)
              add_function_param(current_scope, (SymbolType)$1, 0);

          $$ = create_named_node("Parametro: ", $2.name, $2.line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)$1));

          add_node($$, ast_create(type_label, $2.line));

          free($2.name);
      }
    | tipo_especificador ID OPENKEY CLOSEKEY
      {
          if ($1 == TYPE_VOID)
              semantic_error($2.name, $2.line);

          int inserted = insert_symbol(
              $2.name, (SymbolType)$1, current_scope,
              1, -1, $2.line, 0
          );

          if (!inserted)
              semantic_error($2.name, $2.line);

          if (current_function_registered && inserted)
              add_function_param(current_scope, (SymbolType)$1, 1);

          $$ = create_named_node("Parametro vetor: ", $2.name, $2.line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s[]", get_type_name((SymbolType)$1));

          add_node($$, ast_create(type_label, $2.line));

          free($2.name);
      }
    ;


composto_decl
    : OPENCOL local_declaracoes statement_lista CLOSECOL
      {
          $$.node = ast_create("Bloco", 0);

          add_node($$.node, $2);
          add_node($$.node, $3.node);

          $$.guarantees_return = $3.guarantees_return;
      }
    ;


local_declaracoes
    : local_declaracoes var_declaracao
      {
          $$ = $1;
          add_node($$, $2);
      }
    | /* vazio */
      {
          $$ = ast_create("Declaracoes locais", 0);
      }
    ;


statement_lista
    : statement_lista statement
      {
          $$.node = $1.node;
          add_node($$.node, $2.node);

          /*
             Em uma sequencia de comandos, se algum comando
             garante retorno, os caminhos que chegam ate ele
             tambem terminam com retorno.

             Exemplo:
             if (x > 0) x = 10;
             return x;
          */
          $$.guarantees_return =
              $1.guarantees_return || $2.guarantees_return;
      }
    | /* vazio */
      {
          $$.node = ast_create("Comandos", 0);
          $$.guarantees_return = 0;
      }
    ;


statement
    : expressao_decl
      {
          $$ = $1;
      }
    | composto_decl
      {
          $$ = $1;
      }
    | selecao_decl
      {
          $$ = $1;
      }
    | iteracao_decl
      {
          $$ = $1;
      }
    | retorno_decl
      {
          $$ = $1;
      }
    ;


expressao_decl
    : expressao EOL
      {
          $$.node = ast_create("Expressao", $1.line);
          add_node($$.node, $1.ast);

          $$.guarantees_return = 0;
      }
    | EOL
      {
          $$.node = ast_create("Comando vazio", count_line);
          $$.guarantees_return = 0;
      }
    ;


selecao_decl
    : IF OPENPAR expressao CLOSEPAR statement %prec LOWER_THAN_ELSE
      {
          check_int_scalar($3, "if");

          $$.node = ast_create("IF", $3.line);

          add_node($$.node, $3.ast);
          add_node($$.node, $5.node);

          /* Sem else, a condicao pode ser falsa. */
          $$.guarantees_return = 0;
      }
    | IF OPENPAR expressao CLOSEPAR statement ELSE statement
      {
          check_int_scalar($3, "if");

          $$.node = ast_create("IF-ELSE", $3.line);

          add_node($$.node, $3.ast);
          add_node($$.node, $5.node);
          add_node($$.node, $7.node);

          /*
             O if-else garante retorno somente quando
             os dois caminhos possuem retorno garantido.
          */
          $$.guarantees_return =
              $5.guarantees_return && $7.guarantees_return;
      }
    ;


iteracao_decl
    : WHILE OPENPAR expressao CLOSEPAR statement
      {
          check_int_scalar($3, "while");

          $$.node = ast_create("WHILE", $3.line);

          add_node($$.node, $3.ast);
          add_node($$.node, $5.node);

          /* O while pode nao executar nenhuma vez. */
          $$.guarantees_return = 0;
      }
    ;


retorno_decl
    : RET EOL
      {
          check_empty_return(count_line);

          $$.node = ast_create("RETURN", count_line);
          $$.guarantees_return = 1;
      }
    | RET expressao EOL
      {
          check_value_return($2);

          $$.node = ast_create("RETURN", $2.line);

          add_node($$.node, $2.ast);

          $$.guarantees_return = 1;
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

          $$.ast = ast_create("Atribuicao", $1.line);

          add_node($$.ast, $1.ast);
          add_node($$.ast, $3.ast);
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
          $$ = resolve_array_access($1.name, $1.line, $3);
          free($1.name);
      }
    ;


simples_expressao
    : soma_expressao relacional soma_expressao
      {
          check_int_scalar($1, "expressao");
          check_int_scalar($3, "expressao");

          $$ = create_binary_expression($2, $1, $3);
      }
    | soma_expressao
      {
          $$ = $1;
      }
    ;


relacional
    : MINE  { $$ = "Menor ou igual"; }
    | MINOR { $$ = "Menor"; }
    | MAJE  { $$ = "Maior ou igual"; }
    | MAJOR { $$ = "Maior"; }
    | EQUAL { $$ = "Igual"; }
    | DIFF  { $$ = "Diferente"; }
    ;


soma_expressao
    : soma_expressao soma termo
      {
          check_int_scalar($1, "operacao");
          check_int_scalar($3, "operacao");

          $$ = create_binary_expression($2, $1, $3);
      }
    | termo
      {
          $$ = $1;
      }
    ;


soma
    : SUM   { $$ = "Adicao"; }
    | MINUS { $$ = "Subtracao"; }
    ;


termo
    : termo mult fator
      {
          check_int_scalar($1, "operacao");
          check_int_scalar($3, "operacao");

          $$ = create_binary_expression($2, $1, $3);
      }
    | fator
      {
          $$ = $1;
      }
    ;


mult
    : MULT { $$ = "Multiplicacao"; }
    | DIV  { $$ = "Divisao"; }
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

          char number_label[50];

          snprintf(number_label, sizeof(number_label),
                   "Numero: %d", $1);

          $$.ast = ast_create(number_label, count_line);
      }
    ;


ativacao
    : ID OPENPAR args CLOSEPAR
      {
          $$ = check_function_call($1.name, $1.line, $3);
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
          $$.ast = ast_create("Argumentos", 0);
      }
    ;


arg_lista
    : arg_lista COMMA expressao
      {
          $$ = $1;

          if ($$.count < MAX_PARAMS)
              $$.items[$$.count] = $3;

          $$.count++;

          add_node($$.ast, $3.ast);
      }
    | expressao
      {
          $$.count = 1;
          $$.items[0] = $1;

          $$.ast = ast_create("Argumentos", 0);
          add_node($$.ast, $1.ast);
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

        ast_print(syntax_tree);

        if (semantic_errors > 0)
            printf("Programa possui erros semanticos.\n");
        else {
            printf("Nenhum erro semantico encontrado.\n");
            ir_generate(stdout, syntax_tree);
        }
    }
    else {
        printf("\nPrograma possui erros sintaticos.\n");
    }

    fclose(yyin);

    ast_free(syntax_tree);
    free_symbol_table();

    return resultado;
}

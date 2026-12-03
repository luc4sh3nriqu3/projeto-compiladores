
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"

/* Lista encadeada da tabela */
static SymbolNode *symbol_table = NULL;


/* Retorna o nome do tipo */
const char* get_type_name(SymbolType type)
{
    switch (type) {
        case TYPE_INT:
            return "int";

        case TYPE_VOID:
            return "void";

        case TYPE_FUNCTION:
            return "function";

        default:
            return "unknown";
    }
}


/* Procura um identificador em um escopo */
Symbol* lookup_symbol(const char *name, const char *scope)
{
    SymbolNode *current = symbol_table;

    while (current != NULL) {

        if (strcmp(current->symbol.name, name) == 0 &&
            strcmp(current->symbol.scope, scope) == 0) {

            return &current->symbol;
        }

        current = current->next;
    }

    return NULL;
}


/* Procura um identificador em qualquer escopo */
Symbol* lookup_any_scope(const char *name)
{
    SymbolNode *current = symbol_table;

    while (current != NULL) {

        if (strcmp(current->symbol.name, name) == 0)
            return &current->symbol;

        current = current->next;
    }

    return NULL;
}


/* Insere um identificador */
int insert_symbol(
    const char *name,
    SymbolType type,
    const char *scope,
    int is_array,
    int array_size,
    int line,
    int param_count
)
{
    if (lookup_symbol(name, scope) != NULL)
        return 0;

    SymbolNode *new_node = malloc(sizeof(SymbolNode));

    if (new_node == NULL) {
        fprintf(stderr, "Erro: falha ao alocar memoria.\n");
        exit(EXIT_FAILURE);
    }

    memset(new_node, 0, sizeof(SymbolNode));

    snprintf(new_node->symbol.name, MAX_NAME, "%s", name);

    snprintf(new_node->symbol.scope, MAX_SCOPE, "%s", scope);

    new_node->symbol.type = type;

    new_node->symbol.return_type = TYPE_VOID;

    new_node->symbol.is_array = is_array;

    new_node->symbol.array_size = array_size;

    new_node->symbol.line = line;

    new_node->symbol.param_count = param_count;

    new_node->next = symbol_table;

    symbol_table = new_node;

    return 1;
}


/* Define o retorno da função */
void set_function_return_type(
    const char *name,
    SymbolType return_type
)
{
    Symbol *function = lookup_symbol(name, "global");

    if (function != NULL &&
        function->type == TYPE_FUNCTION) {

        function->return_type = return_type;
    }
}


/* Adiciona um parâmetro à assinatura */
void add_function_param(
    const char *function_name,
    SymbolType param_type,
    int is_array
)
{
    Symbol *function = lookup_symbol(function_name, "global");

    if (function == NULL ||
        function->type != TYPE_FUNCTION)
        return;

    if (function->param_count >= MAX_PARAMS) {
        fprintf(stderr,
                "Erro: quantidade maxima de parametros excedida.\n");
        return;
    }

    int index = function->param_count;

    function->param_types[index] = param_type;

    function->param_is_array[index] = is_array;

    function->param_count++;
}


/* Imprime a tabela de símbolos */
void print_symbol_table(void)
{
    SymbolNode *current = symbol_table;

    printf("\n========== TABELA DE SIMBOLOS ==========\n");

    printf("%-18s %-12s %-12s %-10s %-10s %-10s\n",
           "IDENTIFICADOR",
           "TIPO",
           "ESCOPO",
           "VETOR",
           "TAMANHO",
           "LINHA");

    printf("--------------------------------------------------------------------------\n");

    while (current != NULL) {

        Symbol *symbol = &current->symbol;

        printf("%-18s %-12s %-12s %-10s %-10d %-10d\n",
               symbol->name,
               get_type_name(symbol->type),
               symbol->scope,
               symbol->is_array ? "SIM" : "NAO",
               symbol->array_size,
               symbol->line);

        if (symbol->type == TYPE_FUNCTION) {

            printf("   Retorno: %s | Parametros: ",
                   get_type_name(symbol->return_type));

            if (symbol->param_count == 0) {
                printf("nenhum");
            }
            else {
                for (int i = 0; i < symbol->param_count; i++) {

                    printf("%s%s%s",
                           get_type_name(symbol->param_types[i]),
                           symbol->param_is_array[i] ? "[]" : "",
                           i + 1 < symbol->param_count ? ", " : "");
                }
            }

            printf("\n");
        }

        current = current->next;
    }

    printf("========================================\n\n");
}


/* Libera a memória da tabela */
void free_symbol_table(void)
{
    SymbolNode *current = symbol_table;

    while (current != NULL) {

        SymbolNode *next = current->next;

        free(current);

        current = next;
    }

    symbol_table = NULL;
}

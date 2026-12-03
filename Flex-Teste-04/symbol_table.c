
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"

/* Início da lista encadeada */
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


/* Procura um identificador em um escopo específico */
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

        if (strcmp(current->symbol.name, name) == 0) {
            return &current->symbol;
        }

        current = current->next;
    }

    return NULL;
}


/* Insere um identificador na tabela */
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
    /* Verifica se já existe no mesmo escopo */
    if (lookup_symbol(name, scope) != NULL) {
        return 0;
    }

    SymbolNode *new_node = malloc(sizeof(SymbolNode));

    if (new_node == NULL) {
        fprintf(stderr, "Erro: falha ao alocar memoria.\n");
        exit(EXIT_FAILURE);
    }

    /* Copia os dados do identificador */
    snprintf(new_node->symbol.name, MAX_NAME, "%s", name);

    snprintf(new_node->symbol.scope, MAX_SCOPE, "%s", scope);

    new_node->symbol.type = type;

    new_node->symbol.is_array = is_array;

    new_node->symbol.array_size = array_size;

    new_node->symbol.line = line;

    new_node->symbol.param_count = param_count;

    /* Insere no início da lista */
    new_node->next = symbol_table;

    symbol_table = new_node;

    return 1;
}


/* Imprime todos os identificadores cadastrados */
void print_symbol_table(void)
{
    SymbolNode *current = symbol_table;

    printf("\n========== TABELA DE SIMBOLOS ==========\n");

    printf("%-20s %-15s %-15s %-10s %-10s %-10s\n",
           "IDENTIFICADOR",
           "TIPO",
           "ESCOPO",
           "VETOR",
           "TAMANHO",
           "LINHA");

    printf("--------------------------------------------------------------------------\n");

    while (current != NULL) {

        Symbol *symbol = &current->symbol;

        printf("%-20s %-15s %-15s %-10s %-10d %-10d\n",
               symbol->name,
               get_type_name(symbol->type),
               symbol->scope,
               symbol->is_array ? "SIM" : "NAO",
               symbol->array_size,
               symbol->line);

        current = current->next;
    }

    printf("========================================\n\n");
}


/* Libera toda a memória utilizada */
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

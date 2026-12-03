#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "ast.h"

#define MAX_NAME 100
#define MAX_SCOPE 100
#define MAX_PARAMS 100

typedef enum {
    TYPE_INT,
    TYPE_VOID,
    TYPE_FUNCTION
} SymbolType;

/* Informações sobre uma expressão */
typedef struct {
    SymbolType type;
    int is_array;
    int line;
    ASTNode *ast;
} ExprInfo;

/* Informações sobre os argumentos de uma chamada */
typedef struct {
    int count;
    ExprInfo items[MAX_PARAMS];
    ASTNode *ast;
} ArgList;

typedef struct {
    char name[MAX_NAME];

    SymbolType type;
    SymbolType return_type;

    char scope[MAX_SCOPE];

    int is_array;
    int array_size;

    int line;

    int param_count;

    SymbolType param_types[MAX_PARAMS];
    int param_is_array[MAX_PARAMS];

} Symbol;

typedef struct SymbolNode {
    Symbol symbol;
    struct SymbolNode *next;
} SymbolNode;

int insert_symbol(
    const char *name,
    SymbolType type,
    const char *scope,
    int is_array,
    int array_size,
    int line,
    int param_count
);

Symbol* lookup_symbol(
    const char *name,
    const char *scope
);

Symbol* lookup_any_scope(const char *name);

void set_function_return_type(
    const char *name,
    SymbolType return_type
);

void add_function_param(
    const char *function_name,
    SymbolType param_type,
    int is_array
);

void print_symbol_table(void);

void free_symbol_table(void);

const char* get_type_name(SymbolType type);

#endif
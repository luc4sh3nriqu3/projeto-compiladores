
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#define MAX_NAME 100
#define MAX_SCOPE 100

typedef enum {
    TYPE_INT,
    TYPE_VOID,
    TYPE_FUNCTION
} SymbolType;

typedef struct {
    char name[MAX_NAME];
    SymbolType type;
    char scope[MAX_SCOPE];

    int is_array;
    int array_size;

    int line;

    int param_count;
} Symbol;

typedef struct SymbolNode {
    Symbol symbol;
    struct SymbolNode *next;
} SymbolNode;

/* Insere um identificador na tabela */
int insert_symbol(
    const char *name,
    SymbolType type,
    const char *scope,
    int is_array,
    int array_size,
    int line,
    int param_count
);

/* Procura um identificador no escopo informado */
Symbol* lookup_symbol(
    const char *name,
    const char *scope
);

/* Procura um identificador em qualquer escopo */
Symbol* lookup_any_scope(const char *name);

/* Imprime a tabela de símbolos */
void print_symbol_table(void);

/* Libera a memória da tabela */
void free_symbol_table(void);

/* Retorna o nome do tipo */
const char* get_type_name(SymbolType type);

#endif

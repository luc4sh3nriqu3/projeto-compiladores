#ifndef AST_H
#define AST_H

typedef struct ASTNode {
    char *label;
    int line;

    struct ASTNode *first_child;
    struct ASTNode *next_sibling;

} ASTNode;

/* Cria um novo nó */
ASTNode* ast_create(const char *label, int line);

/* Adiciona um filho ao nó pai */
void ast_add_child(ASTNode *parent, ASTNode *child);

/* Imprime a árvore sintática */
void ast_print(ASTNode *root);

/* Libera toda a memória da árvore */
void ast_free(ASTNode *root);

#endif
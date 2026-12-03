#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"

/* Cria uma cópia de uma string */
static char* copy_string(const char *text)
{
    size_t size = strlen(text) + 1;

    char *copy = malloc(size);

    if (copy == NULL) {
        fprintf(stderr, "Erro: falha ao alocar memoria para a AST.\n");
        exit(EXIT_FAILURE);
    }

    memcpy(copy, text, size);

    return copy;
}

/* Cria um novo nó da AST */
ASTNode* ast_create(const char *label, int line)
{
    ASTNode *node = malloc(sizeof(ASTNode));

    if (node == NULL) {
        fprintf(stderr, "Erro: falha ao alocar memoria para a AST.\n");
        exit(EXIT_FAILURE);
    }

    node->label = copy_string(label);
    node->line = line;

    node->first_child = NULL;
    node->next_sibling = NULL;

    return node;
}

/* Adiciona um filho ao final da lista de filhos */
void ast_add_child(ASTNode *parent, ASTNode *child)
{
    if (parent == NULL || child == NULL)
        return;

    if (parent->first_child == NULL) {
        parent->first_child = child;
        return;
    }

    ASTNode *current = parent->first_child;

    while (current->next_sibling != NULL)
        current = current->next_sibling;

    current->next_sibling = child;
}

/* Imprime os nós recursivamente */
static void print_node(ASTNode *node, int depth)
{
    while (node != NULL) {

        for (int i = 0; i < depth; i++)
            printf("    ");

        printf("- %s", node->label);

        if (node->line > 0)
            printf(" [linha %d]", node->line);

        printf("\n");

        if (node->first_child != NULL)
            print_node(node->first_child, depth + 1);

        node = node->next_sibling;
    }
}

/* Imprime a AST completa */
void ast_print(ASTNode *root)
{
    printf("\n========== ARVORE SINTATICA ==========\n");

    if (root == NULL) {
        printf("(arvore vazia)\n");
    } else {
        print_node(root, 0);
    }

    printf("======================================\n\n");
}

/* Libera a árvore recursivamente */
void ast_free(ASTNode *root)
{
    if (root == NULL)
        return;

    ast_free(root->first_child);
    ast_free(root->next_sibling);

    free(root->label);
    free(root);
}
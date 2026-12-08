#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ir.h"
#include "symbol_table.h"

#define IR_VALUE_SIZE 256

typedef struct {
    char text[IR_VALUE_SIZE];
} IRValue;

typedef struct {
    FILE *output;
    unsigned int next_temporary;
    unsigned int next_label;
    int inside_function;
} IRContext;

static ASTNode* next_child(ASTNode *node)
{
    return node == NULL ? NULL : node->next_sibling;
}

static int has_prefix(const char *text, const char *prefix)
{
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

static IRValue make_value(const char *text)
{
    IRValue value;

    snprintf(value.text, sizeof(value.text), "%s", text);

    return value;
}

static IRValue new_temporary(IRContext *context)
{
    char name[32];

    snprintf(name, sizeof(name), "t%u", context->next_temporary++);

    return make_value(name);
}

static unsigned int new_label(IRContext *context)
{
    return context->next_label++;
}

static void emit_label(IRContext *context, unsigned int label)
{
    fprintf(context->output, "L%u:\n", label);
}

static IRValue generate_expression(IRContext *context, ASTNode *node);
static void generate_node(IRContext *context, ASTNode *node);
static void generate_single_node(IRContext *context, ASTNode *node);

static void generate_parameters(IRContext *context, ASTNode *parameters)
{
    ASTNode *parameter = parameters == NULL ? NULL : parameters->first_child;

    while (parameter != NULL) {
        if (has_prefix(parameter->label, "Parametro: ")) {
            fprintf(context->output, "    param %s\n",
                    parameter->label + strlen("Parametro: "));
        }
        else if (has_prefix(parameter->label, "Parametro vetor: ")) {
            fprintf(context->output, "    param %s[]\n",
                    parameter->label + strlen("Parametro vetor: "));
        }

        parameter = parameter->next_sibling;
    }
}

static IRValue generate_call(IRContext *context, ASTNode *node)
{
    const char *name = node->label + strlen("Chamada de funcao: ");
    ASTNode *arguments = node->first_child;
    ASTNode *argument = arguments == NULL ? NULL : arguments->first_child;
    int argument_count = 0;

    while (argument != NULL) {
        IRValue value = generate_expression(context, argument);

        fprintf(context->output, "    param %s\n", value.text);
        argument_count++;
        argument = argument->next_sibling;
    }

    Symbol *function = lookup_symbol(name, "global");
    int returns_value = strcmp(name, "input") == 0 ||
        (function != NULL && function->return_type == TYPE_INT);

    if (returns_value) {
        IRValue result = new_temporary(context);

        fprintf(context->output, "    %s = call %s, %d\n",
                result.text, name, argument_count);
        return result;
    }

    fprintf(context->output, "    call %s, %d\n", name, argument_count);
    return make_value("");
}

static IRValue generate_expression(IRContext *context, ASTNode *node)
{
    if (node == NULL)
        return make_value("");

    if (has_prefix(node->label, "Numero: "))
        return make_value(node->label + strlen("Numero: "));

    if (has_prefix(node->label, "Variavel: "))
        return make_value(node->label + strlen("Variavel: "));

    if (has_prefix(node->label, "Acesso ao vetor: ")) {
        const char *name = node->label + strlen("Acesso ao vetor: ");
        IRValue index = generate_expression(context, node->first_child);
        IRValue result = new_temporary(context);

        fprintf(context->output, "    %s = %s[%s]\n",
                result.text, name, index.text);
        return result;
    }

    if (has_prefix(node->label, "Chamada de funcao: "))
        return generate_call(context, node);

    if (strcmp(node->label, "Atribuicao") == 0) {
        ASTNode *destination = node->first_child;
        ASTNode *source = next_child(destination);
        IRValue value = generate_expression(context, source);

        if (has_prefix(destination->label, "Acesso ao vetor: ")) {
            const char *name = destination->label + strlen("Acesso ao vetor: ");
            IRValue index = generate_expression(context, destination->first_child);

            fprintf(context->output, "    %s[%s] = %s\n",
                    name, index.text, value.text);
        }
        else {
            const char *name = destination->label + strlen("Variavel: ");

            fprintf(context->output, "    %s = %s\n", name, value.text);
        }

        return value;
    }

    {
        const char *operator = NULL;
        ASTNode *left_node = node->first_child;
        ASTNode *right_node = next_child(left_node);
        IRValue left;
        IRValue right;
        IRValue result;

        if (strcmp(node->label, "Adicao") == 0)
            operator = "+";
        else if (strcmp(node->label, "Subtracao") == 0)
            operator = "-";
        else if (strcmp(node->label, "Multiplicacao") == 0)
            operator = "*";
        else if (strcmp(node->label, "Divisao") == 0)
            operator = "/";
        else if (strcmp(node->label, "Menor") == 0)
            operator = "<";
        else if (strcmp(node->label, "Menor ou igual") == 0)
            operator = "<=";
        else if (strcmp(node->label, "Maior") == 0)
            operator = ">";
        else if (strcmp(node->label, "Maior ou igual") == 0)
            operator = ">=";
        else if (strcmp(node->label, "Igual") == 0)
            operator = "==";
        else if (strcmp(node->label, "Diferente") == 0)
            operator = "!=";

        if (operator == NULL)
            return make_value("");

        left = generate_expression(context, left_node);
        right = generate_expression(context, right_node);
        result = new_temporary(context);

        fprintf(context->output, "    %s = %s %s %s\n",
                result.text, left.text, operator, right.text);
        return result;
    }
}

static void generate_if(IRContext *context, ASTNode *node, int has_else)
{
    ASTNode *condition_node = node->first_child;
    ASTNode *then_node = next_child(condition_node);
    ASTNode *else_node = has_else ? next_child(then_node) : NULL;
    IRValue condition = generate_expression(context, condition_node);
    unsigned int else_label = new_label(context);
    unsigned int end_label = has_else ? new_label(context) : else_label;

    fprintf(context->output, "    ifFalse %s goto L%u\n",
            condition.text, else_label);
    generate_single_node(context, then_node);

    if (has_else) {
        fprintf(context->output, "    goto L%u\n", end_label);
        emit_label(context, else_label);
        generate_single_node(context, else_node);
    }

    emit_label(context, end_label);
}

static void generate_while(IRContext *context, ASTNode *node)
{
    ASTNode *condition_node = node->first_child;
    ASTNode *body_node = next_child(condition_node);
    unsigned int start_label = new_label(context);
    unsigned int end_label = new_label(context);

    emit_label(context, start_label);
    IRValue condition = generate_expression(context, condition_node);

    fprintf(context->output, "    ifFalse %s goto L%u\n",
            condition.text, end_label);
    generate_single_node(context, body_node);
    fprintf(context->output, "    goto L%u\n", start_label);
    emit_label(context, end_label);
}

static void generate_single_node(IRContext *context, ASTNode *node)
{
    if (strcmp(node->label, "Programa") == 0 ||
        strcmp(node->label, "Declaracoes") == 0 ||
        strcmp(node->label, "Comandos") == 0 ||
        strcmp(node->label, "Declaracoes locais") == 0) {
        generate_node(context, node->first_child);
    }
    else if (has_prefix(node->label, "Funcao: ")) {
        const char *name = node->label + strlen("Funcao: ");
        ASTNode *parameters = next_child(node->first_child);
        ASTNode *body = next_child(parameters);

        fprintf(context->output, "\nfunc %s:\n", name);
        context->inside_function = 1;
        generate_parameters(context, parameters);
        generate_single_node(context, body);
        fprintf(context->output, "end %s\n", name);
        context->inside_function = 0;
    }
    else if (has_prefix(node->label, "Variavel: ")) {
        const char *name = node->label + strlen("Variavel: ");
        fprintf(context->output, "    %s %s\n",
                context->inside_function ? "local" : "global", name);
    }
    else if (has_prefix(node->label, "Vetor: ")) {
        const char *name = node->label + strlen("Vetor: ");
        ASTNode *size_node = node->first_child;
        const char *size = "?";

        while (size_node != NULL) {
            if (has_prefix(size_node->label, "Tamanho: ")) {
                size = size_node->label + strlen("Tamanho: ");
                break;
            }
            size_node = size_node->next_sibling;
        }

        fprintf(context->output, "    %s_array %s, %s\n",
                context->inside_function ? "local" : "global", name, size);
    }
    else if (strcmp(node->label, "Bloco") == 0) {
        generate_node(context, node->first_child);
    }
    else if (strcmp(node->label, "Expressao") == 0) {
        generate_expression(context, node->first_child);
    }
    else if (strcmp(node->label, "IF") == 0) {
        generate_if(context, node, 0);
    }
    else if (strcmp(node->label, "IF-ELSE") == 0) {
        generate_if(context, node, 1);
    }
    else if (strcmp(node->label, "WHILE") == 0) {
        generate_while(context, node);
    }
    else if (strcmp(node->label, "RETURN") == 0) {
        if (node->first_child == NULL) {
            fprintf(context->output, "    return\n");
        }
        else {
            IRValue value = generate_expression(context, node->first_child);
            fprintf(context->output, "    return %s\n", value.text);
        }
    }
}

static void generate_node(IRContext *context, ASTNode *node)
{
    while (node != NULL) {
        generate_single_node(context, node);
        node = node->next_sibling;
    }
}

void ir_generate(FILE *output, ASTNode *root)
{
    IRContext context;

    if (output == NULL || root == NULL)
        return;

    context.output = output;
    context.next_temporary = 0;
    context.next_label = 0;
    context.inside_function = 0;

    fprintf(output,
            "\n========== CODIGO INTERMEDIARIO (TRES ENDERECOS) ==========\n");
    generate_node(&context, root);
    fprintf(output,
            "==========================================================\n");
}
#ifndef IR_H
#define IR_H

#include <stdio.h>

#include "ast.h"

void ir_generate(FILE *output, ASTNode *root);

#endif
/*
exp -> termo {soma termo}
soma -> + | -
termo -> fator {mult fator}
mult -> * | /
fator -> (exp) | NUM
*/

#include <stdio.h>
#include <stdlib.h>

#define NUM 8
#define SUM 9
#define MINUS 10
#define MULT 11
#define DIV 12
#define OPENPAR 26
#define CLOSEPAR 27
#define FIM 30
#define TOKEN_EOF (-1)

static FILE *arquivo_tokens;
static int tok;
static int erro_sintatico;

static int getToken(void)
{
	int token;

	if (fscanf(arquivo_tokens, "%d", &token) == 1) {
		return token;
	}

	return TOKEN_EOF;
}

static void advance(void)
{
	tok = getToken();
}

static void ERRO(void)
{
	erro_sintatico = 1;
}

static void eat(int token)
{
	if (tok == token) {
		advance();
	} else {
		ERRO();
	}
}

static void expressao(void);

static void fator(void)
{
	if (tok == OPENPAR) {
		eat(OPENPAR);
		expressao();
		if (!erro_sintatico) {
			eat(CLOSEPAR);
		}
	} else if (tok == NUM) {
		eat(NUM);
	} else {
		ERRO();
	}
}

static void termo(void)
{
	fator();
	while (!erro_sintatico && (tok == MULT || tok == DIV)) {
		eat(tok);
		fator();
	}
}

static void expressao(void)
{
	termo();
	while (!erro_sintatico && (tok == SUM || tok == MINUS)) {
		eat(tok);
		termo();
	}
}

int main(void)
{
	FILE *arquivo_saida;
	int sentenca_valida;

	arquivo_tokens = fopen("Flex-Teste-04/tokens.txt", "r");
	if (arquivo_tokens == NULL) {
		perror("Erro ao abrir Flex-Teste-04/tokens.txt");
		return 1;
	}

	arquivo_saida = fopen("Flex-Teste-04/sentencas.txt", "w");
	if (arquivo_saida == NULL) {
		perror("Erro ao criar Flex-Teste-04/sentencas.txt");
		fclose(arquivo_tokens);
		return 1;
	}

	advance();
	expressao();
	sentenca_valida = !erro_sintatico && tok == FIM;

	if (sentenca_valida) {
		advance();
		sentenca_valida = tok == TOKEN_EOF;
	}

	if (sentenca_valida) {
		fprintf(arquivo_saida, "Sentenca valida\n");
		printf("Sentenca valida\n");
	} else {
		fprintf(arquivo_saida, "Sentenca invalida\n");
		printf("Sentenca invalida\n");
	}

	fclose(arquivo_saida);
	fclose(arquivo_tokens);
	return sentenca_valida ? 0 : 1;
}


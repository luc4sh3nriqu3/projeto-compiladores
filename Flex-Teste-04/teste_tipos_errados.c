int primeiro(int a)
{
    return a;
}

int vetor(int a[])
{
    return a[0];
}

void semRetorno(void)
{
    return;
}

void main(void)
{
    int dados[5];
    int resultado;

    resultado = primeiro(10);

    resultado = primeiro(dados);

    resultado = vetor(10);

    resultado = primeiro(semRetorno());

    return;
}
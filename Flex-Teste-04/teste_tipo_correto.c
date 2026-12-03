int soma(int a, int b)
{
    return a + b;
}

int primeiro(int a[])
{
    return a[0];
}

void main(void)
{
    int valores[5];
    int resultado;

    resultado = soma(10, 20);
    resultado = primeiro(valores);

    output(resultado);

    return;
}
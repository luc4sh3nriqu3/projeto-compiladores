int calcular(int x)
{
    if (x > 0)
        x = 10;

    return x;
}

void main(void)
{
    int a;
    a = calcular(5);
}
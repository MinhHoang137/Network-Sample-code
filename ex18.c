#include <stdio.h>
#include <limits.h>

int m[20] = { 0 };
int d[20][20] = { 0 };
int x[20] = { 0 };
int n = 0;
int minDistance = INT_MAX;
int D_MIN = INT_MAX;

int check(int v)
{
    return m[v] == 0;
}

void try(int i, int distance)
{
    for (int v = 0;v < n;v++)
    {
        if (check(v))
        {
            x[i] = v;
            m[v] = 1;
            if (i == n - 1)
            {
                if (distance + d[x[i-1]][x[i]] + d[x[i]][x[0]] < minDistance)
                {
                    minDistance = distance + d[x[i-1]][x[i]] + d[x[i]][x[0]];
                }
            }else
            {
                //n - i khoang cach nua -> tot nhat (n - i) * D_MIN
                if (D_MIN * (n - i) + distance + d[x[i-1]][x[i]] < minDistance)
                {
                    try(i + 1, distance + d[x[i-1]][x[i]]);
                }
            }
            m[v] = 0;
            x[i] = 0;
        }
    }
}

int main()
{
    scanf("%d", &n);
    for (int i = 0;i < n;i++)
    {
        for (int j = 0;j < n;j++)
        {
            scanf("%d", &d[i][j]);
            if (i != j && d[i][j] < D_MIN)
            {
                D_MIN = d[i][j];
            }
        }
    }
    x[0] = 0;
    m[0] = 1;
    try(1, 0);
    printf("%d", minDistance);
}
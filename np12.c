#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main()
{
    int x = 0;
    if (fork() == 0)
    {
        x = x + 2;
        printf("Child: Hello Forking!\n");
        exit(0);
    }else 
    {
        x = x + 1;
        printf("Parent: Hello Forking!\n");
    }

    fgetc(stdin);
}
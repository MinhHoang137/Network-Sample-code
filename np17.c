#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>  
#include <arpa/inet.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pthread.h>
#include <unistd.h>

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;

int g_clientSockets[1024] = { 0 };
int g_clientCount = 0;
void* ClientThread(void* arg)
{
    int c = *((int*)arg);
    while (0 == 0)
    {
        char buffer[1024] = { 0 };
        printf("Waiting for data...\n");
        int r = recv(c, buffer, sizeof(buffer) - 1, 0);
        if (r > 0)
        {
            for (int i = 0;i < g_clientCount;i++)
            {
                if (g_clientSockets[i] != c)
                {
                    send(g_clientSockets[i], buffer, strlen(buffer), 0);
                }
            }
        }else
            break;
    }
    printf("A client has disconnected!\n");
}

int main()
{
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(9999);
    saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    if (bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
    {
        listen(s, 10);
        while (0 == 0)
        {
            printf("Wait for a client...\n");
            int c = accept(s, NULL, 0);
            g_clientSockets[g_clientCount++] = c;
            pthread_t tid = 0;
            int* arg = (int*)calloc(1, sizeof(int));
            *arg = c;
            pthread_create(&tid, NULL, ClientThread, (void*)arg);
        }
    }else
    {
        printf("Failed to bind!\n");
    }
    close(s);
}
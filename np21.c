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
#include <dirent.h>
#include <sys/select.h>
typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;
int g_clientSockets[1024] = { 0 };
int g_clientCount = 0;
int main()
{
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(8888);
    saddr.sin_addr.s_addr = 0;
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (bind(s, (SOCKADDR*)&saddr, sizeof(saddr)) == 0)
    {
        listen(s, 10);
        fd_set read;
        while (0 == 0)
        {
            FD_ZERO(&read);
            FD_SET(s, &read);
            for (int i = 0;i < g_clientCount;i++)
            {
                FD_SET(g_clientSockets[i], &read);
            }
            int n = select(FD_SETSIZE, &read, NULL, NULL, NULL);
            if (n > 0)
            {
                if (FD_ISSET(s, &read))
                {
                    int c = accept(s, NULL, NULL);
                    printf("A new client connected.\n");
                    g_clientSockets[g_clientCount++] = c;
                }
                for (int i = 0;i < g_clientCount;i++)
                {
                    if (FD_ISSET(g_clientSockets[i], &read))
                    {
                        char data[1024] = { 0 };
                        recv(g_clientSockets[i], data, sizeof(data) - 1, 0);
                        for (int j = 0;j < g_clientCount;j++)
                        {
                            if (j != i)
                                send(g_clientSockets[j], data, strlen(data), 0);
                        }
                    }
                }
            }
        }
    }else
        printf("Failed to bind.\n");
    
    close(s);
}
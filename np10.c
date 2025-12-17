#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>  
#include <arpa/inet.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;

SOCKADDR_IN g_Addr[1024] = { 0 };
int g_count = 0;

int main()
{
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(5000);
    saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
    {
        while (0 == 0)
        {
            char buffer[1024] = { 0 };
            SOCKADDR_IN tmpAddr;
            int tmpLen = sizeof(SOCKADDR_IN);
            printf("Receiving...\n");
            recvfrom(s, buffer, sizeof(buffer) - 1, 0, (SOCKADDR*)&tmpAddr, &tmpLen);
            printf("Received: %s from %s\n", buffer, inet_ntoa(tmpAddr.sin_addr));
            int found = 0;
            for (int i = 0;i < g_count;i++)
            {
                if (g_Addr[i].sin_addr.s_addr == tmpAddr.sin_addr.s_addr)
                {
                    found = 1;
                    break;
                }
            }
            if (found == 0)
            {
                memcpy(&g_Addr[g_count], &tmpAddr, sizeof(tmpAddr));
                g_count++;
                printf("New client added!\n");
            }

            for (int i = 0;i < g_count;i++)
            {
                if (g_Addr[i].sin_addr.s_addr != tmpAddr.sin_addr.s_addr)
                {
                    sendto(s, buffer, strlen(buffer), 0, (SOCKADDR*)&g_Addr[i], sizeof(SOCKADDR));
                }
            }
        }
    }else
        printf("Faild to bind!\n");
    
    close(s);
}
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

int main()
{
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    int d = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    SOCKADDR_IN saddr, caddr;
    caddr.sin_family = AF_INET;
    caddr.sin_port = htons(6000);
    caddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    if (bind(d, (SOCKADDR*)&caddr, sizeof(SOCKADDR)) == 0)
    {
        saddr.sin_family = AF_INET;
        saddr.sin_port = htons(5000);
        saddr.sin_addr.s_addr = inet_addr("127.0.0.1");


        while (0 == 0)
        {
            printf("Type something: ");
            char buffer[1024] = { 0 };
            fgets(buffer, sizeof(buffer) - 1, stdin);
            int sent = sendto(s, buffer, strlen(buffer), 0, (SOCKADDR*)&saddr, sizeof(SOCKADDR));
            printf("Sent: %d bytes\n", sent);

            memset(buffer, 0, sizeof(buffer));
            SOCKADDR_IN tmpAddr;
            int tmpLen = sizeof(SOCKADDR_IN);
            printf("Receiving...");
            int received = recvfrom(d, buffer, sizeof(buffer) - 1, 0, (SOCKADDR*)&tmpAddr, &tmpLen);
            if (received > 0)
                printf("Received: %d bytes from %s: %s\n", received, inet_ntoa(tmpAddr.sin_addr), buffer);
            else
                break;
        }
    }else
    {
        printf("Failed to bind\n");
    }

    close(d);
    close(s);
}
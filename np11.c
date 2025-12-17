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
    int on = 1;
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, &on, sizeof(int));
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(5000);
    saddr.sin_addr.s_addr = inet_addr("255.255.255.255");
    while (0 == 0)
    {
        char buffer[1024] = { 0 };
        fgets(buffer, sizeof(buffer) - 1, stdin);
        int sent = sendto(s, buffer, strlen(buffer), 0, (SOCKADDR*)&saddr, sizeof(SOCKADDR));
        printf("Sent: %d bytes\n", sent);
    }
}
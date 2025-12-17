#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>  
#include <arpa/inet.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;

int main()
{
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(5000);
    saddr.sin_addr.s_addr = inet_addr("172.20.32.1");
    int error = connect(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR_IN));
    if (error == 0)
    {
        while (0 == 0)
        {
            char buffer[1024] = { 0 };
            fgets(buffer, sizeof(buffer) - 1, stdin);
            send(s, buffer, strlen(buffer), 0);
            memset(buffer, 0, sizeof(buffer));
            printf("Waiting for data...\n");
            int r = recv(s, buffer, sizeof(buffer) - 1, 0);
            if (r >= 0)
                printf("Received %d bytes: %s\n", r, buffer);
            else
            {
                printf("Bye!\n");
                close(s);
                break;
            }
        }
    }else
    {
        printf("Failed to connect!\n");
    }
}
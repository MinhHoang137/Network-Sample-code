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
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKADDR_IN saddr, caddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(9999);
    saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    int error = bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR_IN));
    if (error == 0)
    {
        listen(s, 10);
        while (0 == 0)
        {
            int clen = sizeof(SOCKADDR_IN);
            printf("Waiting for client!\n");
            int d = accept(s, (SOCKADDR*)&caddr, &clen);
            if (d > 0)
            {
                while (0 == 0)
                {
                    printf("Waiting for command...\n");
                    char buffer[1024] = { 0 };
                    int r = recv(d, buffer, sizeof(buffer) - 1, 0);
                    if (r > 0)
                    {
                        printf("Received %d bytes: %s\n", r, buffer);
                        while (buffer[strlen(buffer) - 1] == '\r' || buffer[strlen(buffer) - 1] == '\n')
                        {
                            buffer[strlen(buffer) - 1] = 0;
                        }
                        sprintf(buffer + strlen(buffer), "%s", " > out.txt");
                        system(buffer);
                        FILE* f = fopen("out.txt", "rt");
                        while (!feof(f))
                        {
                            memset(buffer, 0, sizeof(buffer));
                            fgets(buffer, sizeof(buffer) - 1, f);
                            send(d, buffer, strlen(buffer), 0);
                        }
                    }else
                    {
                        printf("Failed to received!\n");
                        close(d);   
                        break;
                    }
                }
            }else
            {
                printf("Failed to accept!\n");
                close(s);
                return 0;
            }
        }
    }else
    {
        printf("Failed to bind!\n");
        close(s);
        return 0;
    }
}
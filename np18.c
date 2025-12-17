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
#include <sys/time.h>

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;
const short RRQ = 1;
const short WRQ = 2;
const short DATA = 3;
const short ACK = 4;
const short ERR = 5;

typedef struct _arg
{
    SOCKADDR_IN addr;
    char buffer[1024];
}ARG;

void* ReadThread(void* arg)
{
    ARG* tmp = (ARG*)arg;
    char buffer[1024] = { 0 };
    memcpy(buffer, tmp->buffer, sizeof(buffer));
    char file[1024] = { 0 };
    strcpy(file, buffer + 2);

    int d = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct timeval to;
    to.tv_sec = 5;
    to.tv_usec = 0;
    setsockopt(d, SOL_SOCKET, SO_RCVTIMEO, &to, sizeof(to));

    FILE* f = fopen(file, "rb");
    if (f != NULL)
    {
        unsigned short block = 1;
        int r = 0;
        while (!feof(f))
        {
            char packet[1024] = { 0 };
            r = fread(packet + 4, 1, 512, f);
            packet[0] = 0;
            packet[1] = DATA;
            packet[2] = (block >> 8) & 0xFF;
            packet[3] = block & 0xFF;
            unsigned short opcode = 0;
            while (opcode != ACK)
            {    
                sendto(d, packet, r + 4, 0, (SOCKADDR*)&tmp->addr, sizeof(SOCKADDR));
                char ack[1024] = { 0 };
                int r = recvfrom(d, ack, sizeof(ack), 0, NULL, 0);
                opcode = (ack[0] << 8) | ack[1];
            }
            block++;
        }
        if (r == 512)
        {
            char packet[1024] = { 0 };
            packet[0] = 0;
            packet[1] = DATA;
            packet[2] = (block >> 8) & 0xFF;
            packet[3] = block & 0xFF;
            sendto(d, packet, 4, 0, (SOCKADDR*)&tmp->addr, sizeof(SOCKADDR));
        }

        fclose(f);
        close(d);
        free(arg);
    }else
    {
        char packet[1024] = { 0 };
        packet[0] = 0;
        packet[1] = ERR;
        packet[2] = 0;
        packet[3] = 0;
        strcpy(packet+4, "Failed to open");
        sendto(d, packet, strlen(packet + 4) + 5, 0, (SOCKADDR*)&tmp->addr, sizeof(SOCKADDR));
        close(d);
        free(arg);
    }
    
    return NULL;
}

void* WriteThread(void* arg)
{
    return NULL;
}

int main()
{   
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(9999);
    saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    if (bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
    {
        char buffer[1024] = { 0 };
        SOCKADDR_IN caddr;
        int clen = sizeof(SOCKADDR);
        int r = recvfrom(s, buffer, sizeof(buffer), 0, (SOCKADDR*)&caddr, &clen);
        if (r > 0)
        {
            unsigned short opcode = (buffer[0] << 8) | buffer[1];
            if (opcode == RRQ)
            {
                pthread_t tid;
                ARG* arg = (ARG*)calloc(1, sizeof(ARG));
                arg->addr = caddr;
                memcpy(arg->buffer, buffer, sizeof(buffer));
                pthread_create(&tid, NULL, ReadThread, arg);
            }//else if (opcode == WRQ)
            //{
            //    pthread_t tid;
            //    pthread_create(&tid, NULL, WriteThread, NULL);
            //}
        }
    }else
    {
        printf("Failed to bind!\n");
    }
    close(s);
    getchar();
}
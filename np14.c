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

// signal dùng để thông báo từ tiến trình con về tiến trình cha
// sigrtmin là tín hiệu thời gian thực đầu tiên, có giá trị lớn hơn hoặc bằng SIGUSR2
// tín hiệu thời gian thực là tín hiệu có thể xếp hàng đợi, không bị bỏ qua
// khi nhiều tín hiệu cùng loại được gửi đến, chúng sẽ được xử lý theo thứ tự
#define MY_SIGNAL SIGRTMIN + 1

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;
int g_sockets[1024] = { 0 };
int g_count = 0;
int s = 0;
int parentPID = 0;

void sig_handler(int sig)
{
    // sigint -> ctrl+c
    if (sig == SIGINT)
    {
        printf("Ctrl+C!\n");
        close(s);
        exit(0);
    }

    // sigchld -> tiến trình con kết thúc
    if (sig == SIGCHLD)
    {
        printf("A child process has been terminated!\n");
    }

    // tín hiệu từ tiến trình con, có dữ liệu kèm theo
    if (sig == MY_SIGNAL)
    {
        printf("A signal from a child process\n");
        int tmp = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        SOCKADDR_IN tmpAddr;
        tmpAddr.sin_family = AF_INET;
        tmpAddr.sin_port = htons(9999);
        tmpAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        connect(tmp, (SOCKADDR*)&tmpAddr, sizeof(SOCKADDR));
        char buffer[1024] = { 0 };
        recv(tmp, buffer, sizeof(buffer) - 1, 0);
        close(tmp);
        sscanf(buffer, "%d", &tmp);
        for (int i = 0;i < g_count;i++)
        {
            if (g_sockets[i] != tmp)
            {
                char* data = strstr(buffer, " ") + 1;
                send(g_sockets[i], data, strlen(data), 0);
            }
        }
    }
}

int main()
{
    parentPID = getpid();

    // đăng ký xử lý tín hiệu
    signal(SIGINT, sig_handler);
    signal(SIGCHLD, sig_handler);
    signal(MY_SIGNAL, sig_handler);

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(8888);
    saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
    if (bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
    {
        listen(s, 10);
        while (0 == 0)
        {
            SOCKADDR_IN caddr;
            int clen = sizeof(SOCKADDR_IN);
            printf("Parent: waiting for connection!\n");
            int d = accept(s, (SOCKADDR*)&caddr, &clen);
            printf("Parent: one more client connected!\n");
            g_sockets[g_count++] = d;
            if (fork() == 0)
            {
                close(s);
                while (0 == 0)
                {
                    char buffer[1024] = { 0 };
                    printf("Child: waiting for data\n");
                    int received = recv(d, buffer, sizeof(buffer) - 1, 0);
                    if (received > 0)
                    {
                        printf("Child: received %d bytes: %s\n", received, buffer);
                        // tạo socket tạm thời để gửi dữ liệu về tiến trình cha
                        int tmp1 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
                        SOCKADDR_IN tmpAddr;
                        tmpAddr.sin_family = AF_INET;
                        tmpAddr.sin_port = htons(9999);
                        tmpAddr.sin_addr.s_addr = 0; // lắng nghe trên tất cả các địa chỉ IP
                        if (bind(tmp1, (SOCKADDR*)&tmpAddr, sizeof(tmpAddr)) == 0)
                        {
                            listen(tmp1, 10); 
                            // gửi tín hiệu đến tiến trình cha     
                            union sigval v;   
                            sigqueue(parentPID, MY_SIGNAL, v);

                            int tmpLen = sizeof(SOCKADDR);
                            int tmp2 = accept(tmp1, (SOCKADDR*)&tmpAddr, &tmpLen);
                            char data[2048] = { 0 };
                            sprintf(data, "%d %s", d, buffer);
                            send(tmp2, data, strlen(data), 0);
                            sleep(1);
                            close(tmp2);
                            close(tmp1);
                            printf("Child: socket closed\n");
                        }else
                            printf("Child: failed to bind\n");
                    }else
                    {
                        printf("Child: disconnected!\n");
                        exit(0);
                    }
                }
            }
        }
    }else
    {
        printf("Failed to bind!\n");
        close(s);
    }
}
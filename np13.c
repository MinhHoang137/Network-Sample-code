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
    // khởi tạo socket máy chủ
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKADDR_IN saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(8888);

    // lắng nghe trên tất cả các địa chỉ IP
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
            // tạo tiến trình con để xử lý kết nối
            // bản chất đa tiến trình là tạo ra nhiều bản sao của tiến trình cha
            if (fork() == 0) // fork != 0 là tiến trình cha
            {
                // tiến trình con
                // đóng socket máy chủ để tránh rò rỉ tài nguyên
                // vì tiến trình con không sử dụng socket này
                // s trong tiến trình cha vẫn mở
                close(s);
                while (0 == 0)
                {
                    char buffer[1024] = { 0 };
                    int received = recv(d, buffer, sizeof(buffer) - 1, 0);
                    if (received > 0)
                    {
                        printf("Child: received %d bytes: %s\n", received, buffer);
                    }else
                    {
                        printf("Child: disconnected!\n");
                        exit(0);
                    }
                }
            }
            // đóng client socket trong tiến trình cha vì
            // tiến trình cha không sử dụng socket này
            close(d);
        }
    }else
    {
        printf("Failed to bind!\n");
        close(s);
    }
}
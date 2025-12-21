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

#define MY_SIGNAL SIGRTMIN + 1

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;

typedef char STRING[1024];

int parentPID = 0;

STRING g_clients[1024] = { 0 };
int g_count = 0;


void sig_handler(int sig)
{
    /* Xử lý tín hiệu:
     * - SIGCHLD: thu tiến trình con đã kết thúc (tránh zombie)
     * - MY_SIGNAL (tín hiệu thời gian thực): tiến trình con báo cho
     *   parent rằng nó cần danh sách client; parent sẽ gửi UDP tới
     *   cổng loopback 8000 với thông tin LIST.
     * Lưu ý: handler hiện tại gọi nhiều hàm không async-signal-safe
     * (ví dụ printf, socket, sendto). Đây là thiết kế của ví dụ,
     * nhưng trên thực tế nên tránh làm I/O phức tạp trong signal handler.
     */
    if (sig == SIGCHLD)
    {
        int statloc;
        pid_t pid;
        while ((pid = waitpid(-1, &statloc, WNOHANG)) > 0)
        {
            printf("A child process has been terminated: %d\n", pid);
        }
    }
    if (sig == MY_SIGNAL)
    {
        printf("Got a signal from a child process!\n");
        usleep(100000);
        char buffer[65536] = { 0 };
        sprintf(buffer,"LIST %d", g_count);
        for (int i = 0;i < g_count;i++)
        {
            sprintf(buffer + strlen(buffer)," %s", g_clients[i]);
        }
        SOCKADDR_IN caddr;
        caddr.sin_family = AF_INET;
        caddr.sin_port = htons(8000);
        caddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        int c = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        sendto(c, buffer, strlen(buffer), 0, (SOCKADDR*)&caddr, sizeof(SOCKADDR));
        close(c);
    }
}

int main()
{
    /* Ghi lại PID của tiến trình parent và đăng ký handler cho tín hiệu */
    parentPID = getpid();
    /* Đăng ký xử lý SIGCHLD để thu tiến trình con */
    signal(SIGCHLD, sig_handler);
    /* Đăng ký xử lý tín hiệu thời gian thực MY_SIGNAL mà child sẽ dùng */
    signal(MY_SIGNAL, sig_handler);

    /* Stage: tạo UDP socket s1 để nhận lệnh REG từ client (port 5000) */
    int s1 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    SOCKADDR_IN saddr1;
    saddr1.sin_family = AF_INET;
    saddr1.sin_port = htons(5000);
    saddr1.sin_addr.s_addr = inet_addr("0.0.0.0");
    if (bind(s1, (SOCKADDR*)&saddr1, sizeof(SOCKADDR)) == 0)
    {
        /* Sau khi bind thành công: fork một child để xử lý các yêu cầu LIST */
        if (fork() == 0)
        {
            /* Child: lắng nghe UDP trên port 6000 để nhận lệnh LIST */
            int s2 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            SOCKADDR_IN saddr2;
            saddr2.sin_family = AF_INET;
            saddr2.sin_port = htons(6000);
            saddr2.sin_addr.s_addr = inet_addr("0.0.0.0");
            if (bind(s2, (SOCKADDR*)&saddr2, sizeof(SOCKADDR)) == 0)
            {
                /* Vòng lặp child: chờ LIST, báo parent bằng sigqueue,
                 * sau đó bind tới port 8000 để nhận dữ liệu LIST từ parent
                 * và gửi trả cho requester. */
                while (0 == 0)
                {
                    SOCKADDR_IN caddr;
                    int clen = sizeof(SOCKADDR_IN);
                    char buffer[65536] = { 0 };
                    int received = recvfrom(s2, buffer, sizeof(buffer) - 1, 0, (SOCKADDR*)&caddr, &clen);
                    if (received > 0 && strncmp(buffer, "LIST", 4) == 0)
                    {
                        printf("Received a LIST command.\n");
                        /* Báo parent chuẩn bị gửi dữ liệu LIST qua loopback:8000 */
                        union sigval v;
                        sigqueue(parentPID, MY_SIGNAL, v);
                        /* Child sau đó bind/listen tới 127.0.0.1:8000 và recv */
                        int s3 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
                        SOCKADDR_IN saddr3;
                        saddr3.sin_port = htons(8000);
                        saddr3.sin_family = AF_INET;
                        saddr3.sin_addr.s_addr = inet_addr("127.0.0.1");
                        if (bind(s3, (SOCKADDR*)&saddr3, sizeof(SOCKADDR)) == 0)
                        {
                            memset(buffer, 0, sizeof(buffer));
                            received = recvfrom(s3, buffer, sizeof(buffer) - 1, 0, NULL, 0);
                            if (received > 0)
                            {
                                printf("Replied with: %s.\n", buffer);
                                /* Gửi phản hồi trở lại client yêu cầu trên s2 */
                                sendto(s2, buffer, strlen(buffer), 0, (SOCKADDR*)&caddr, clen);
                            }
                            close(s3);
                        } else
                        {
                            printf("Failed to bind to port 8000!\n");
                            close(s3);
                            close(s2);
                            exit(0);
                        }
                    }
                }
            } else
            {
                printf("Failed to bind to port 6000!\n");
                close(s2);
            }
            exit(0);
        }

        /* Parent: vòng lặp chính xử lý đăng ký REG từ client trên s1 */
        while (0 == 0)
        {
            SOCKADDR_IN caddr;
            int clen = sizeof(SOCKADDR_IN);
            char buffer[65536] = { 0 };
            int received = recvfrom(s1, buffer, sizeof(buffer) - 1, 0, (SOCKADDR*)&caddr, &clen);
            if (received > 0 && strncmp(buffer, "REG ", 4) == 0)
            {
                /* Trích tên client từ payload và thêm vào danh sách nếu mới */
                char tmp[1024] = { 0 };
                sscanf(buffer + 4, "%s", tmp);
                int i = 0;
                for (i = 0; i < g_count; i++)
                {
                    if (strcmp(g_clients[i], tmp) == 0)
                    {
                        break;
                    }
                }
                if (i == g_count)
                {
                    strcpy(g_clients[g_count], tmp);
                    g_count++;
                    printf("Added a new client with name: %s\n", tmp);
                }
            }
        }
    } else
    {
        printf("Failed to bind to port 5000!\n");
        close(s1);
    }
}

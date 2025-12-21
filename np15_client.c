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

typedef struct sockaddr SOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN;

typedef char STRING[1024];

/* Mục tiêu chương trình (tóm tắt):
 * - Client này dùng UDP broadcast để discovery/đăng ký và dùng TCP
 *   để chuyển file trực tiếp giữa các peer.
 * - Cấu trúc chương trình:
 *   + Tiến trình con: lắng nghe UDP trên cổng 7000 để nhận thông báo
 *     "SEND <file> <name>"; nếu gửi tới tên của client này thì trả về
 *     "MYIP MYPORT" và mở listener TCP trên MYPORT để nhận file.
 *   + Tiến trình cha: định kỳ broadcast lệnh REG và đọc lệnh từ stdin
 *     (LIST, SEND). Khi gửi SEND, cha broadcast yêu cầu, nhận IP:port
 *     của peer đích và kết nối TCP để gửi file.
 *
 * Biến chính:
 * - MYIP: địa chỉ IP mà client quảng bá.
 * - MYPORT: cổng TCP để nhận file.
 * - MYNAME: tên logic của client dùng để server/peer định tuyến yêu cầu.
 */

char* MYIP = "172.20.38.136";
int MYPORT = 10000;
char* MYNAME = "UNAME_001";

void sig_handler(int sig)
{
    if (sig == SIGCHLD)
    {
        int statloc;
        pid_t pid;
        while ((pid = waitpid(-1, &statloc, WNOHANG)) > 0)
        {
            printf("A child process has been terminated: %d\n", pid);
        }
    }
}

int main()
{
    /* Đăng ký xử lý SIGCHLD để thu tiến trình con khi kết thúc */
    signal(SIGCHLD, sig_handler);

    if (fork() == 0)
    {
        /* Tiến trình con: lắng nghe UDP trên cổng 7000 để nhận lệnh SEND */
        int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        SOCKADDR_IN saddr, caddr;
        saddr.sin_family = AF_INET;
        saddr.sin_port = htons(7000);
        saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
        if (bind(s, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
        {
            /* Vòng lặp chờ thông điệp SEND <file> <name> */
            while (0 == 0)
            {
                char buffer[65546] = { 0 };
                int clen = sizeof(SOCKADDR);
                int received = recvfrom(s, buffer, sizeof(buffer) - 1, 0, (SOCKADDR*)&caddr, &clen);

                // strncmp: so sánh n ký tự đầu tiên của 2 chuỗi
                if (received > 0 && strncmp(buffer, "SEND", 4) == 0)
                {
                    char command[1024] = { 0 };
                    char file[1024] = { 0 };
                    char name[1024] = { 0 };

                    /* Phân tích lệnh nhận được */
                    sscanf(buffer, "%s%s%s", command, file, name);
                    /* Nếu yêu cầu gửi hướng tới MYNAME, trả về MYIP MYPORT */
                    if (strcmp(name, MYNAME) == 0)
                    {
                        memset(buffer, 0, sizeof(buffer));
                        sprintf(buffer, "%s %d", MYIP, MYPORT);
                        sendto(s, buffer, strlen(buffer), 0, (SOCKADDR*)&caddr, clen);

                        /* Mở listener TCP trên MYPORT để nhận file từ peer */
                        int ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
                        saddr.sin_family = AF_INET;
                        saddr.sin_port = htons(MYPORT);
                        saddr.sin_addr.s_addr = inet_addr("0.0.0.0");
                        if (bind(ls, (SOCKADDR*)&saddr, sizeof(SOCKADDR)) == 0)
                        {
                            listen(ls, 10);
                            int ds = accept(ls, NULL, 0);
                            int flen = 0;
                            recv(ds, &flen, 4, 0);
                            int bs = 2 * 1024 * 1024;
                            char* buffer = (char*)calloc(bs, 1);
                            int received = 0;
                            /* Lưu ý: mã gốc mở out.dat ở chế độ "rb" (đọc). Ý định
                             * thực tế ở đây là ghi file nhận được; phần này chỉ để
                             * giữ nguyên logic ban đầu (không thay đổi hành vi). */
                            FILE* f = fopen("out.dat", "rb");
                            while (received < flen)
                            {
                                int tmp = recv(ds, buffer, sizeof(buffer), 0);
                                if (tmp > 0)
                                {
                                    fwrite(buffer, tmp, 1, f);
                                    received += tmp;
                                } else
                                    break;
                            }
                            fclose(f);
                            free(buffer);
                            close(ds);
                            if (received == flen)
                            {
                                printf("Received file OK\n");
                            } else
                                printf("Failed to receive a file\n");

                        } else
                        {
                            printf("Failed to bind!\n");
                            close(ls);
                        }
                    }
                }
            }
        }
        exit(0);
    }

    /*
     * Giai đoạn: parent process (sau khi fork)
     * - Tạo socket UDP để gửi broadcast (REG/LIST/SEND)
     * - Vòng lặp chính: gửi REG, đọc lệnh từ stdin, xử lý LIST/SEND
     */
    int bs = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    int on = 1;

    /* Cho phép gửi broadcast */
    setsockopt(bs, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    /* Thiết lập địa chỉ đích cho các loại lệnh khác nhau */
    SOCKADDR_IN raddr, laddr, saddr;
    /* raddr: nơi gửi lệnh REG tới server (port 5000) */
    raddr.sin_family = AF_INET;
    raddr.sin_port = htons(5000);
    raddr.sin_addr.s_addr = inet_addr("255.255.255.255");
    /* laddr: gửi LIST (port 6000) */
    laddr.sin_family = AF_INET;
    laddr.sin_port = htons(6000);
    laddr.sin_addr.s_addr = inet_addr("255.255.255.255");
    /* saddr: gửi SEND (port 7000) */
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(7000);
    saddr.sin_addr.s_addr = inet_addr("255.255.255.255");

    while (0 == 0)
    {
        /* Stage: broadcast REG to announce this client to server */
        char buffer[65536] = { 0 };
        sprintf(buffer, "REG %s", MYNAME);
        sendto(bs, buffer, strlen(buffer), 0, (SOCKADDR*)&raddr, sizeof(SOCKADDR));

        /* Stage: đọc lệnh từ người dùng (stdin) */
        memset(buffer, 0, sizeof(buffer));
        fgets(buffer, sizeof(buffer) - 1, stdin);

        /* Stage: xử lý LIST - gửi yêu cầu LIST và in phản hồi từ server */
        if (strncmp(buffer, "LIST", 4) == 0)
        {
            sendto(bs, buffer, strlen(buffer), 0, (SOCKADDR*)&laddr, sizeof(SOCKADDR));
            memset(buffer, 0, sizeof(buffer));
            /* Nhận phản hồi: dùng kích thước buffer cố định (không dùng strlen) */
            int received = recvfrom(bs, buffer, sizeof(buffer) - 1, 0, NULL, 0);
            printf("Received %d bytes from the server.\n", received);
            printf("%s\n", buffer);
        }

        /* Stage: xử lý SEND - gửi yêu cầu cho mạng để tìm peer nhận file */
        if (strncmp(buffer, "SEND", 4) == 0)
        {
            char command[1024] = { 0 };
            char file[1024] = { 0 };
            char name[1024] = { 0 };
            sscanf(buffer, "%s%s%s", command, file, name);

            /* Gửi broadcast SEND tới mạng */
            sendto(bs, buffer, strlen(buffer), 0, (SOCKADDR*)&saddr, sizeof(SOCKADDR));
            memset(buffer, 0, sizeof(buffer));
            /* NHỚ: dùng sizeof(buffer)-1 làm tham số nhận thay vì strlen(buffer)-1
             * (strlen(buffer) bằng 0 ở đây), nên dùng như dưới để tránh lỗi.
             */
            recvfrom(bs, buffer, sizeof(buffer) - 1, 0, NULL, 0);

            /* Chờ ngắn để tiến trình con remote có thể bind và listen TCP */
            usleep(100000);
            char ip[1024] = { 0 };
            int port = 0;
            sscanf(buffer, "%s%d", ip, &port);

            /* Kết nối TCP tới peer và truyền file */
            int tcps = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            SOCKADDR_IN taddr;
            taddr.sin_family = AF_INET;
            taddr.sin_port = htons(port);
            taddr.sin_addr.s_addr = inet_addr(ip);
            if (connect(tcps, (SOCKADDR*)&taddr, sizeof(SOCKADDR)) == 0)
            {
                FILE* f = fopen(file, "rb");
                /* Lấy kích thước file và gửi trước khi bắt đầu truyền */
                fseek(f, SEEK_END, 0);
                int flen = ftell(f);
                fseek(f, SEEK_SET, 0);
                send(tcps, &flen, 4, 0);
                int sent = 0;
                /* bs ở đây là kích thước buffer cho việc đọc file */
                int bs = 10 * 1024 * 1024;
                char* data = (char*)calloc(bs, 1);
                while (sent < flen)
                {
                    int r = fread(data, 1, sizeof(data), f);
                    int tmpSent = 0;
                    while (tmpSent < r)
                    {
                        int tmp = send(tcps, data + tmpSent, r - tmpSent, 0);
                        if (tmp > 0)
                        {
                            tmpSent += tmp;
                        } else
                            break;
                    }
                    sent += tmpSent;
                }
                fclose(f);
                free(data);
            } else
            {
                printf("Failed to connect.\n");
                close(tcps);
            }
        }
    }
}
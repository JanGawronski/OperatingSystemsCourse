#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <signal.h>

#define BUF_SIZE 1024

int sockfd;

void cleanup(int signo) {
    send(sockfd, "STOP\n", 5, 0);
    close(sockfd);
    printf("\nDisconnected.\n");
    exit(0);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <name> <server_ip> <port>\n", argv[0]);
        exit(1);
    }
    char *name = argv[1];
    char *ip = argv[2];
    int port = atoi(argv[3]);

    signal(SIGINT, cleanup);

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv = {.sin_family=AF_INET, .sin_port=htons(port)};
    inet_pton(AF_INET, ip, &serv.sin_addr);
    connect(sockfd, (struct sockaddr*)&serv, sizeof(serv));

    char buf[BUF_SIZE];
    snprintf(buf, sizeof(buf), "REGISTER %s\n", name);
    send(sockfd, buf, strlen(buf), 0);
    recv(sockfd, buf, sizeof(buf)-1, 0);

    fd_set readfds;
    while (1) {
        FD_ZERO(&readfds);
        FD_SET(0, &readfds);
        FD_SET(sockfd, &readfds);
        int maxfd = sockfd;
        select(maxfd+1, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(0, &readfds)) {
            fgets(buf, sizeof(buf), stdin);
            send(sockfd, buf, strlen(buf), 0);
        }
        if (FD_ISSET(sockfd, &readfds)) {
            int n = recv(sockfd, buf, sizeof(buf)-1, 0);
            if (n<=0) { printf("Server closed\n"); break; }
            buf[n] = '\0';
            if (strcmp(buf, "PING\n")==0) {
                send(sockfd, "ALIVE\n", 6, 0);
            } else {
                printf("%s", buf);
            }
        }
    }

    close(sockfd);
    return 0;
}

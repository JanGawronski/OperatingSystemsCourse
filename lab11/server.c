#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <time.h>

#define MAX_CLIENTS 10
#define BUF_SIZE 1024
#define PING_INTERVAL 10

typedef struct {
    int sockfd;
    char name[32];
    time_t last_alive;
} client_t;

client_t clients[MAX_CLIENTS];

void broadcast(const char *msg, int except_fd) {
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].sockfd != -1 && clients[i].sockfd != except_fd) {
            send(clients[i].sockfd, msg, strlen(msg), 0);
        }
    }
}

int find_client_by_name(const char *name) {
    for (int i = 0; i < MAX_CLIENTS; ++i)
        if (clients[i].sockfd != -1 && strcmp(clients[i].name, name)==0)
            return i;
    return -1;
}

int find_free_slot() {
    for (int i = 0; i < MAX_CLIENTS; ++i)
        if (clients[i].sockfd == -1)
            return i;
    return -1;
}

void remove_client(int idx) {
    close(clients[idx].sockfd);
    clients[idx].sockfd = -1;
    printf("Client [%s] disconnected\n", clients[idx].name);
}

void send_list(int idx) {
    char buf[BUF_SIZE];
    strcpy(buf, "LIST:");
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].sockfd != -1) {
            strcat(buf, " ");
            strcat(buf, clients[i].name);
        }
    }
    strcat(buf, "\n");
    send(clients[idx].sockfd, buf, strlen(buf), 0);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }
    int port = atoi(argv[1]);
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr = {.sin_family = AF_INET, .sin_port = htons(port), .sin_addr.s_addr = INADDR_ANY};
    bind(listen_fd, (struct sockaddr*)&serv_addr, sizeof(serv_addr));
    listen(listen_fd, 5);
    printf("Server listening on port %d\n", port);

    for (int i = 0; i < MAX_CLIENTS; ++i) clients[i].sockfd = -1;

    fd_set readfds;
    time_t last_ping = time(NULL);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(listen_fd, &readfds);
        int maxfd = listen_fd;
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i].sockfd != -1) {
                FD_SET(clients[i].sockfd, &readfds);
                if (clients[i].sockfd > maxfd) maxfd = clients[i].sockfd;
            }
        }
        struct timeval tv = {1,0};
        select(maxfd+1, &readfds, NULL, NULL, &tv);

        if (FD_ISSET(listen_fd, &readfds)) {
            int newfd = accept(listen_fd, NULL, NULL);
            int slot = find_free_slot();
            if (slot == -1) {
                send(newfd, "Server full\n", 12, 0);
                close(newfd);
            } else {
                char buf[BUF_SIZE];
                int n = recv(newfd, buf, sizeof(buf)-1, 0);
                buf[n] = '\0';
                if (sscanf(buf, "REGISTER %31s", clients[slot].name)==1) {
                    clients[slot].sockfd = newfd;
                    clients[slot].last_alive = time(NULL);
                    printf("Client [%s] registered\n", clients[slot].name);
                    send(newfd, "OK\n", 3, 0);
                } else {
                    send(newfd, "Error: expected REGISTER <name>\n", 32, 0);
                    close(newfd);
                }
            }
        }

        for (int i = 0; i < MAX_CLIENTS; ++i) {
            int fd = clients[i].sockfd;
            if (fd != -1 && FD_ISSET(fd, &readfds)) {
                char buf[BUF_SIZE];
                int n = recv(fd, buf, sizeof(buf)-1, 0);
                if (n <= 0) { remove_client(i); continue; }
                buf[n] = '\0';

                if (strncmp(buf, "LIST", 4)==0) {
                    send_list(i);
                }
                else if (strncmp(buf, "2ALL ",5)==0) {
                    char msg[BUF_SIZE];
                    snprintf(msg, sizeof(msg), "[%s][%ld] %s", clients[i].name, time(NULL), buf+5);
                    broadcast(msg, fd);
                }
                else if (strncmp(buf, "2ONE ",5)==0) {
                    char target[32], text[BUF_SIZE];
                    if (sscanf(buf+5, "%31s %[^\n]", target, text)==2) {
                        int j = find_client_by_name(target);
                        if (j!=-1) {
                            char msg[BUF_SIZE];
                            snprintf(msg, sizeof(msg), "[%s][%ld] %s\n",
                                     clients[i].name, time(NULL), text);
                            send(clients[j].sockfd, msg, strlen(msg),0);
                        } else {
                            send(fd, "Error: no such client\n",22,0);
                        }
                    }
                }
                else if (strncmp(buf, "STOP",4)==0) {
                    remove_client(i);
                }
                else if (strncmp(buf, "ALIVE",5)==0) {
                    clients[i].last_alive = time(NULL);
                }
            }
        }

        time_t now = time(NULL);
        if (now - last_ping >= PING_INTERVAL) {
            for (int i = 0; i < MAX_CLIENTS; ++i) {
                if (clients[i].sockfd != -1) {
                    if (now - clients[i].last_alive > 2*PING_INTERVAL) {
                        remove_client(i);
                    } else {
                        send(clients[i].sockfd, "PING\n", 5, 0);
                    }
                }
            }
            last_ping = now;
        }
    }

    return 0;
}

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define MAX_CLIENTS  10
#define MAX_ID_LEN   32
#define MAX_MSG_LEN  512
#define ALIVE_INT    5
#define ALIVE_TIMEOUT 10 

typedef struct {
    char      id[MAX_ID_LEN];
    struct sockaddr_in addr;
    time_t    last_alive;
    int       active;
} client_t;

client_t clients[MAX_CLIENTS];
int       sockfd;
int       port;

void handle_exit(int sig) {
    close(sockfd);
    printf("\nServer terminated.\n");
    exit(0);
}

void current_timestamp(char *buf, size_t sz) {
    time_t now = time(NULL);
    struct tm tm = *localtime(&now);
    strftime(buf, sz, "%Y-%m-%d %H:%M:%S", &tm);
}

int add_client(const char *id, struct sockaddr_in *addr) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].id, id) == 0) {
            clients[i].addr = *addr;
            clients[i].last_alive = time(NULL);
            return i;
        }
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i].active) {
            strncpy(clients[i].id, id, MAX_ID_LEN);
            clients[i].addr = *addr;
            clients[i].last_alive = time(NULL);
            clients[i].active = 1;
            printf("Registering client [%s] (%s:%d)\n",
                   clients[i].id,
                   inet_ntoa(addr->sin_addr),
                   ntohs(addr->sin_port));
            return i;
        }
    }
    return -1;
}

void remove_client(int idx) {
    if (!clients[idx].active) return;
    printf("Deleting client [%s]\n", clients[idx].id);
    clients[idx].active = 0;
}

int find_client_by_id(const char *id) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

void send_to_client(int idx, const char *msg) {
    if (!clients[idx].active) return;
    sendto(
        sockfd,
        msg,
        strlen(msg) + 1,
        0,
        (struct sockaddr *)&clients[idx].addr,
        sizeof(clients[idx].addr)
    );
}

void broadcast(const char *msg, int skip_idx) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && i != skip_idx) {
            send_to_client(i, msg);
        }
    }
}

void handle_LIST(int sender_idx) {
    char buffer[MAX_MSG_LEN];
    buffer[0] = 0;
    strcat(buffer, "ACTIVE:");
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active) {
            strcat(buffer, " ");
            strcat(buffer, clients[i].id);
        }
    }
    send_to_client(sender_idx, buffer);
}

void server_loop() {
    char      buf[MAX_MSG_LEN + 1];
    struct sockaddr_in cli_addr;
    socklen_t addrlen = sizeof(cli_addr);
    time_t    last_ping = time(NULL);

    while (1) {
        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select");
            exit(1);
        }
        if (ready > 0 && FD_ISSET(sockfd, &readfds)) {
            ssize_t n = recvfrom(
                sockfd,
                buf,
                MAX_MSG_LEN,
                0,
                (struct sockaddr *)&cli_addr,
                &addrlen
            );
            if (n <= 0) continue;
            buf[n] = '\0';

            char *cmd = strtok(buf, " ");
            if (!cmd) continue;

            if (strcmp(cmd, "INIT") == 0) {
                char *id = strtok(NULL, " ");
                if (!id) continue;
                int idx = add_client(id, &cli_addr);
                if (idx < 0) {
                    const char *msg = "ERROR: server full";
                    sendto(sockfd, msg, strlen(msg) + 1, 0,
                           (struct sockaddr *)&cli_addr, addrlen);
                } else {
                    const char *msg = "INIT_OK";
                    sendto(sockfd, msg, strlen(msg) + 1, 0,
                           (struct sockaddr *)&cli_addr, addrlen);
                }

            } else if (strcmp(cmd, "LIST") == 0) {
                char *id = strtok(NULL, " ");
                if (!id) continue;
                int idx = find_client_by_id(id);
                if (idx >= 0) {
                    handle_LIST(idx);
                }

            } else if (strcmp(cmd, "2ALL") == 0) {
                char *id = strtok(NULL, " ");
                char *msg_body = strtok(NULL, "");
                if (!id || !msg_body) continue;

                int idx = find_client_by_id(id);
                if (idx < 0) continue;

                char timestamp[64];
                current_timestamp(timestamp, sizeof(timestamp));

                char full_msg[MAX_MSG_LEN];
                snprintf(full_msg, MAX_MSG_LEN, "[%s] %s: %s",
                         timestamp, id, msg_body);
                broadcast(full_msg, idx);

            } else if (strcmp(cmd, "2ONE") == 0) {
                char *from_id = strtok(NULL, " ");
                char *to_id   = strtok(NULL, " ");
                char *msg_body = strtok(NULL, "");
                if (!from_id || !to_id || !msg_body) continue;

                int idx_from = find_client_by_id(from_id);
                int idx_to   = find_client_by_id(to_id);
                if (idx_from < 0 || idx_to < 0) continue;

                char timestamp[64];
                current_timestamp(timestamp, sizeof(timestamp));

                char full_msg[MAX_MSG_LEN];
                snprintf(full_msg, MAX_MSG_LEN, "[%s] %s->%s: %s",
                         timestamp, from_id, to_id, msg_body);
                send_to_client(idx_to, full_msg);

            } else if (strcmp(cmd, "STOP") == 0) {
                char *id = strtok(NULL, " ");
                if (!id) continue;
                int idx = find_client_by_id(id);
                if (idx >= 0) {
                    remove_client(idx);
                }

            } else if (strcmp(cmd, "ALIVE_ACK") == 0) {
                char *id = strtok(NULL, " ");
                if (!id) continue;
                int idx = find_client_by_id(id);
                if (idx >= 0) {
                    clients[idx].last_alive = time(NULL);
                }

            } else {
                printf("Unknown command: %s\n", cmd);
                continue;
            }
        }

        time_t now = time(NULL);
        if (now - last_ping >= ALIVE_INT) {
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (clients[i].active) {
                    send_to_client(i, "ALIVE");
                }
            }
            last_ping = now;
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].active) {
                if (now - clients[i].last_alive > ALIVE_TIMEOUT) {
                    printf("No response from [%s], deleting it.\n", clients[i].id);
                    remove_client(i);
                }
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }
    port = atoi(argv[1]);
    signal(SIGINT, handle_exit);

    for (int i = 0; i < MAX_CLIENTS; i++)
        clients[i].active = 0;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("bind");
        close(sockfd);
        exit(1);
    }

    printf("UDP server started on port %d\n", port);
    server_loop();

    return 0;
}

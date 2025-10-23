#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_ID_LEN   32
#define MAX_MSG_LEN  512

int               sockfd;
struct sockaddr_in serv_addr;
char              client_id[MAX_ID_LEN];

volatile int      running = 1;

void *receiver_thread(void *arg) {
    char buf[MAX_MSG_LEN + 1];
    struct sockaddr_in from_addr;
    socklen_t addrlen = sizeof(from_addr);

    while (running) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int ready = select(sockfd + 1, &readfds, NULL, NULL, &tv);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select (receiver)");
            break;
        }
        if (ready > 0 && FD_ISSET(sockfd, &readfds)) {
            ssize_t n = recvfrom(
                sockfd,
                buf,
                MAX_MSG_LEN,
                0,
                (struct sockaddr *)&from_addr,
                &addrlen
            );
            if (n <= 0) continue;
            buf[n] = '\0';

            if (strcmp(buf, "ALIVE") == 0) {
                char reply[MAX_MSG_LEN];
                snprintf(reply, MAX_MSG_LEN, "ALIVE_ACK %s", client_id);
                sendto(sockfd, reply, strlen(reply) + 1, 0,
                       (struct sockaddr *)&serv_addr, sizeof(serv_addr));
            }
            else if (strncmp(buf, "ACTIVE:", 7) == 0) {
                printf(">>> List of active clients:%s\n", buf + 7);
            }
            else if (strcmp(buf, "INIT_OK") == 0) {
                printf(">>> Registered on server.\n");
            }
            else {
                printf("%s\n", buf);
            }
        }
    }
    return NULL;
}

void cleanup_and_exit(int sig) {
    char msg[MAX_MSG_LEN];
    snprintf(msg, MAX_MSG_LEN, "STOP %s", client_id);
    sendto(sockfd, msg, strlen(msg) + 1, 0,
           (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    running = 0;
    close(sockfd);
    printf("\nClient terminated.\n");
    exit(0);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <client_id> <server_ip> <server_port>\n", argv[0]);
        exit(1);
    }
    strncpy(client_id, argv[1], MAX_ID_LEN);
    char *server_ip = argv[2];
    int   server_port = atoi(argv[3]);

    signal(SIGINT, cleanup_and_exit);

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket");
        exit(1);
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(server_port);
    if (inet_pton(AF_INET, server_ip, &serv_addr.sin_addr) <= 0) {
        fprintf(stderr, "Incorrect server adress.\n");
        exit(1);
    }

    char init_msg[MAX_MSG_LEN];
    snprintf(init_msg, MAX_MSG_LEN, "INIT %s", client_id);
    sendto(
        sockfd,
        init_msg,
        strlen(init_msg) + 1,
        0,
        (struct sockaddr *)&serv_addr,
        sizeof(serv_addr)
    );

    pthread_t tid;
    if (pthread_create(&tid, NULL, receiver_thread, NULL) != 0) {
        perror("pthread_create");
        cleanup_and_exit(0);
    }

    char line[MAX_MSG_LEN + 1];
    while (running && fgets(line, MAX_MSG_LEN, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "LIST", 4) == 0) {
            char msg[MAX_MSG_LEN];
            snprintf(msg, MAX_MSG_LEN, "LIST %s", client_id);
            sendto(sockfd, msg, strlen(msg) + 1, 0,
                   (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        }
        else if (strncmp(line, "2ALL ", 5) == 0) {
            char *text = line + 5;
            char msg[MAX_MSG_LEN];
            snprintf(msg, MAX_MSG_LEN, "2ALL %s %s", client_id, text);
            sendto(sockfd, msg, strlen(msg) + 1, 0,
                   (struct sockaddr *)&serv_addr, sizeof(serv_addr));
        }
        else if (strncmp(line, "2ONE ", 5) == 0) {
            char *to_id = strtok(line + 5, " ");
            char *text  = strtok(NULL, "");
            if (to_id && text) {
                char msg[MAX_MSG_LEN];
                snprintf(msg, MAX_MSG_LEN, "2ONE %s %s %s", client_id, to_id, text);
                sendto(sockfd, msg, strlen(msg) + 1, 0,
                       (struct sockaddr *)&serv_addr, sizeof(serv_addr));
            } else {
                printf("Error: usage: 2ONE <client_id> <message>\n");
            }
        }
        else if (strncmp(line, "STOP", 4) == 0) {
            cleanup_and_exit(0);
        }
        else {
            printf("Unknown command. Available: LIST, 2ALL <message>, 2ONE <target> <message>, STOP\n");
        }
    }

    pthread_join(tid, NULL);
    close(sockfd);
    return 0;
}

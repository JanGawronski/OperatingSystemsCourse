#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>

#define MAX_CLIENTS 10
#define MAX_TEXT    512

#define INIT_MSG_TYPE    1
#define CHAT_MSG_TYPE    2

typedef struct {
    long mtype;
    int client_id;
    key_t qkey;
    char mtext[MAX_TEXT];
} client_msg_t;

typedef struct {
    long mtype;
    int client_id;
    char mtext[MAX_TEXT];
} server_msg_t;

int main() {
    key_t skey = ftok("/tmp", 'S');
    if (skey == -1) {
        perror("ftok"); exit(1);
    }

    int server_qid = msgget(skey, IPC_CREAT | 0666);
    if (server_qid == -1) {
        perror("msgget"); exit(1);
    }
    printf("Server started. Queue ID: %d\n", server_qid);

    int client_qids[MAX_CLIENTS] = {0};
    int client_count = 0;

    client_msg_t cmsg;
    server_msg_t smsg;

    while (1) {
        if (msgrcv(server_qid, &cmsg, sizeof(cmsg) - sizeof(long), 0, 0) == -1) {
            perror("msgrcv"); continue;
        }

        if (cmsg.mtype == INIT_MSG_TYPE) {
            if (client_count >= MAX_CLIENTS) {
                fprintf(stderr, "Max clients reached\n");
                continue;
            }
            int c_qid = msgget(cmsg.qkey, 0);
            if (c_qid == -1) {
                perror("msgget client"); continue;
            }
            int new_id = client_count;
            client_qids[new_id] = c_qid;
            client_count++;

            smsg.mtype = new_id + 1;
            smsg.client_id = new_id;
            snprintf(smsg.mtext, MAX_TEXT, "%d", new_id);
            if (msgsnd(c_qid, &smsg, sizeof(smsg) - sizeof(long), 0) == -1) {
                perror("msgsnd ack");
            }
            printf("Client %d connected, qid=%d\n", new_id, c_qid);
        }
        else if (cmsg.mtype == CHAT_MSG_TYPE) {
            for (int i = 0; i < client_count; i++) {
                if (i == cmsg.client_id) continue;
                smsg.mtype = CHAT_MSG_TYPE;
                smsg.client_id = cmsg.client_id;
                strncpy(smsg.mtext, cmsg.mtext, MAX_TEXT);
                if (msgsnd(client_qids[i], &smsg, sizeof(smsg) - sizeof(long), 0) == -1) {
                    perror("msgsnd broadcast");
                }
            }
            printf("Broadcast from %d: %s\n", cmsg.client_id, cmsg.mtext);
        }
    }

    msgctl(server_qid, IPC_RMID, NULL);
    return 0;
}
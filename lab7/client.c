#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>
#include <signal.h>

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

int server_qid;
int client_qid;
int client_id;

void cleanup(int signo) {
    msgctl(client_qid, IPC_RMID, NULL);
    exit(0);
}

void listener() {
    server_msg_t smsg;
    while (1) {
        if (msgrcv(client_qid, &smsg, sizeof(smsg) - sizeof(long), 0, 0) == -1) {
            perror("msgrcv client");
            continue;
        }
        printf("Client %d: %s\n", smsg.client_id, smsg.mtext);
    }
}

int main() {
    signal(SIGINT, cleanup);

    key_t skey = ftok("/tmp", 'S');
    if (skey == -1) { perror("ftok server"); exit(1); }
    server_qid = msgget(skey, 0);
    if (server_qid == -1) { perror("msgget server"); exit(1); }

    key_t ckey = ftok("/tmp", getpid() & 0xFF);
    if (ckey == -1) { perror("ftok client"); exit(1); }
    client_qid = msgget(ckey, IPC_CREAT | 0666);
    if (client_qid == -1) { perror("msgget client"); exit(1); }

    client_msg_t cmsg;
    cmsg.mtype = INIT_MSG_TYPE;
    cmsg.qkey = ckey;
    if (msgsnd(server_qid, &cmsg, sizeof(cmsg) - sizeof(long), 0) == -1) {
        perror("msgsnd init"); exit(1); }

    server_msg_t smsg;
    if (msgrcv(client_qid, &smsg, sizeof(smsg) - sizeof(long), 0, 0) == -1) {
        perror("msgrcv ack"); exit(1); }
    client_id = smsg.client_id;
    printf("Connected as client %d\n", client_id);

    if (fork() == 0) {
        listener();
        return 0;
    }

    char buf[MAX_TEXT];
    while (fgets(buf, MAX_TEXT, stdin)) {
        size_t len = strlen(buf);
        if (buf[len-1] == '\n') buf[len-1] = '\0';
        cmsg.mtype = CHAT_MSG_TYPE;
        cmsg.client_id = client_id;
        strncpy(cmsg.mtext, buf, MAX_TEXT);
        if (msgsnd(server_qid, &cmsg, sizeof(cmsg) - sizeof(long), 0) == -1) {
            perror("msgsnd chat");
        }
    }

    cleanup(0);
    return 0;
}

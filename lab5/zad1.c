#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

void custom_handler(int sig) {
    printf("Handler: Received SIGUSR1\n");
}

int main(int argc, char *argv[]) {
    if(argc != 2) {
        fprintf(stderr, "Usage: %s [none|ignore|handler|mask]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    char *option = argv[1];
    
    if(strcmp(option, "ignore") == 0) {
        signal(SIGUSR1, SIG_IGN);
        printf("Enabled ignoring SIGUSR1\n");
    } else if(strcmp(option, "handler") == 0) {
        signal(SIGUSR1, custom_handler);
        printf("Set custom handler for SIGUSR1\n");
    } else if(strcmp(option, "mask") == 0) {
        sigset_t mask;
        sigemptyset(&mask);
        sigaddset(&mask, SIGUSR1);
        sigprocmask(SIG_BLOCK, &mask, NULL);
        printf("SIGUSR1 was masked\n");
    } else if(strcmp(option, "none") == 0) {
        printf("Done nothing\n");
    } else {
        fprintf(stderr, "Usage: %s [none|ignore|handler|mask]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    printf("Sending SIGUSR1 to myself...\n");
    raise(SIGUSR1);
    
    if(strcmp(option, "mask") == 0) {
        sigset_t pending;
        sigpending(&pending);
        if(sigismember(&pending, SIGUSR1)) {
            printf("SIGUSR1 pending\n");
        } else {
            printf("SIGUSR1 not pending\n");
        }
        sigprocmask(SIG_UNBLOCK, &pending, NULL);
    }
    
    return 0;
}

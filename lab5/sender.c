#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t confirmation = 0;

void sigusr1_handler(int sig, siginfo_t *info, void *ucontext) {
    int confirmed_mode = info->si_value.sival_int;
    printf("Sender: Received confirmation from catcher, mode: %d\n", confirmed_mode);
    confirmation = 1;
}

int main(int argc, char *argv[]) {
    if(argc != 3) {
        fprintf(stderr, "Usage: %s <catcher's PID> <mode [1-5]>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    pid_t catcher_pid = atoi(argv[1]);
    int mode = atoi(argv[2]);
    
    struct sigaction sa;
    sa.sa_sigaction = sigusr1_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    if(sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Sigaction error");
        exit(EXIT_FAILURE);
    }
    
    union sigval sval;
    sval.sival_int = mode;
    if(sigqueue(catcher_pid, SIGUSR1, sval) == -1) {
        perror("Sigqueue error");
        exit(EXIT_FAILURE);
    }
    
    sigset_t mask;
    sigemptyset(&mask);
    while(!confirmation) {
        sigsuspend(&mask);
    }
    
    printf("Sender: Received confirmation. Exiting..\n");
    
    return 0;
}

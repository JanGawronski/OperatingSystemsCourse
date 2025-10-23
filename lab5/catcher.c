#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t current_mode = 0;
volatile sig_atomic_t count = 0;
volatile sig_atomic_t mode_changed = 0;

void sigusr1_handler(int sig, siginfo_t *info, void *ucontext) {
    int received_mode = info->si_value.sival_int;
    current_mode = received_mode;
    count++;
    mode_changed = 1;
    printf("Catcher: Received SIGUSR1 in mode %d\n", received_mode);
    
    pid_t sender_pid = info->si_pid;
    union sigval sval;
    sval.sival_int = received_mode;
    if(sigqueue(sender_pid, SIGUSR1, sval) == -1) {
        perror("Sigqueue error");
    }
}

void sigint_handler(int sig) {
    printf("Catcher: Received CTRL+C\n");
}

int main() {
    printf("Catcher's PID: %d\n", getpid());
    
    struct sigaction sa;
    sa.sa_sigaction = sigusr1_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    if(sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Sigaction error");
        exit(EXIT_FAILURE);
    }
    
    signal(SIGINT, SIG_DFL);
    
    while(1) {
        if(mode_changed) {
            mode_changed = 0;
            switch(current_mode) {
                case 1:
                    printf("Mode 1: Number of received signals: %d\n", count);
                    break;
                case 2: {
                    int num = 0;
                    printf("Mode 2: Printing number every second. Waiting for mode change...\n");
                    while(!mode_changed) {
                        printf("%d\n", num++);
                        sleep(1);
                    }
                    break;
                }
                case 3:
                    signal(SIGINT, SIG_IGN);
                    printf("Mode 3: Ignoring CTRL+C\n");
                    break;
                case 4:
                    struct sigaction sa;

                    sa.sa_handler = sigint_handler;
                    sigemptyset(&sa.sa_mask);
                    sa.sa_flags = SA_RESTART;
                
                    if (sigaction(SIGINT, &sa, NULL) == -1) {
                        perror("Sigaction error");
                        exit(EXIT_FAILURE);
                    }
                    printf("Mode 4: Setting custom handler for CTRL+C\n");
                    break;
                case 5:
                    printf("Mode 5: Exiting....\n");
                    exit(0);
                    break;
                default:
                    printf("Expecting mode from 1 to 5. Got %d\n", current_mode);
            }
        }
        if (mode_changed == 0)
            pause();
    }
    
    return 0;
}

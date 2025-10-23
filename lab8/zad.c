#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <semaphore.h>
#include <sys/wait.h>

#define N_USERS 3
#define M_PRINTERS 2
#define QUEUE_SIZE 5
#define TASK_LEN 10
#define SHM_NAME "/print_queue_shm"

typedef struct {
    char text[TASK_LEN + 1];
} task_t;

typedef struct {
    int head;
    int tail;
    task_t queue[QUEUE_SIZE];
    sem_t mutex;
    sem_t slots;
    sem_t items;
} shm_t;

void generate_task(char *buf) {
    for (int i = 0; i < TASK_LEN; ++i)
        buf[i] = 'a' + rand() % 26;
    buf[TASK_LEN] = '\0';
}

void user_process(shm_t *shm) {
    srand(time(NULL) ^ getpid());
    while (1) {
        char text[TASK_LEN + 1];
        generate_task(text);
        sem_wait(&shm->slots);
        sem_wait(&shm->mutex);
        strncpy(shm->queue[shm->tail].text, text, TASK_LEN + 1);
        printf("[USER %d] Task: %s (pos %d)\n", getpid(), text, shm->tail);
        shm->tail = (shm->tail + 1) % QUEUE_SIZE;
        sem_post(&shm->mutex);
        sem_post(&shm->items);
        sleep(rand() % 5 + 1);
    }
}

void printer_process(shm_t *shm) {
    while (1) {
        sem_wait(&shm->items);
        sem_wait(&shm->mutex);
        char text[TASK_LEN + 1];
        strncpy(text, shm->queue[shm->head].text, TASK_LEN + 1);
        printf("[PRINTER %d] Printing: %s (pos %d)\n", getpid(), text, shm->head);
        shm->head = (shm->head + 1) % QUEUE_SIZE;
        sem_post(&shm->mutex);
        sem_post(&shm->slots);
        for (int i = 0; i < TASK_LEN; ++i) {
            putchar(text[i]);
            fflush(stdout);
            sleep(1);
        }
        putchar('\n');
        printf("[PRINTER %d] Done: %s\n", getpid(), text);
    }
}

int main() {
    srand(time(NULL));
    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open");
        exit(EXIT_FAILURE);
    }
    if (ftruncate(fd, sizeof(shm_t)) < 0) {
        perror("ftruncate");
        exit(EXIT_FAILURE);
    }
    shm_t *shm = mmap(NULL, sizeof(shm_t), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }
    shm->head = 0;
    shm->tail = 0;
    sem_init(&shm->mutex, 1, 1);
    sem_init(&shm->slots, 1, QUEUE_SIZE);
    sem_init(&shm->items, 1, 0);
    for (int i = 0; i < N_USERS; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork user");
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            user_process(shm);
            exit(EXIT_SUCCESS);
        }
    }
    for (int i = 0; i < M_PRINTERS; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork printer");
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            printer_process(shm);
            exit(EXIT_SUCCESS);
        }
    }
    for (int i = 0; i < N_USERS + M_PRINTERS; ++i)
        wait(NULL);
    sem_destroy(&shm->mutex);
    sem_destroy(&shm->slots);
    sem_destroy(&shm->items);
    munmap(shm, sizeof(shm_t));
    shm_unlink(SHM_NAME);
    return 0;
}

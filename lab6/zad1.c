#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <math.h>

double f(double x) {
    return 4.0 / (x * x + 1.0);
}

double integral(double a, double b, double h) {
    double sum = 0.0;
    for (double x = a; x < b; x += h)
        sum += f(x) * h;
    return sum;
}

int main(int argc, char *argv[]) {
    if(argc != 3) {
        fprintf(stderr, "Usage: %s <step_h> <n_proc>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    double h = atof(argv[1]);
    int n_max = atoi(argv[2]);
    
    for (int k = 1; k <= n_max; ++k) {
        struct timeval start, end;
        gettimeofday(&start, NULL);

        double result_total = 0.0;
        int pipes[k][2];
        pid_t pids[k];
        
        double interval = 1.0 / k;
        
        for (int i = 0; i < k; i++) {
            if (pipe(pipes[i]) == -1) {
                perror("pipe");
                exit(EXIT_FAILURE);
            }
            pids[i] = fork();
            if (pids[i] < 0) {
                perror("fork");
                exit(EXIT_FAILURE);
            } else if (pids[i] == 0) {
                close(pipes[i][0]); 
                double a = i * interval;
                double b = (i+1) * interval;
                double partial = integral(a, b, h);
                if (write(pipes[i][1], &partial, sizeof(double)) != sizeof(double)) {
                    perror("write");
                    exit(EXIT_FAILURE);
                }
                close(pipes[i][1]);
                exit(EXIT_SUCCESS);
            } else {
                close(pipes[i][1]);
            }
        }
        
        for (int i = 0; i < k; i++) {
            double partial = 0.0;
            if (read(pipes[i][0], &partial, sizeof(double)) != sizeof(double)) {
                perror("read");
                exit(EXIT_FAILURE);
            }
            result_total += partial;
            close(pipes[i][0]);
            wait(NULL);
        }

        gettimeofday(&end, NULL);
        double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
        printf("Number of processes: %d, integral = %.12f, execution time = %.6f seconds\n", k, result_total, elapsed);
    }
    return 0;
}

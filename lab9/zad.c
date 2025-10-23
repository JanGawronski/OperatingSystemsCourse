#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct {
    int         thread_id;
    long long   start_idx;
    long long   end_idx;
    long double dx;
    long double partial_sum;
} thread_data_t;

void* compute_chunk(void* arg) {
    thread_data_t* d = (thread_data_t*)arg;
    long double sum = 0.0L;
    long double c   = 0.0L;
    for (long long i = d->start_idx; i < d->end_idx; ++i) {
        long double x = (i + 0.5L) * d->dx;
        long double y = 4.0L / (x*x + 1.0L) - c;
        long double t = sum + y;
        c            = (t - sum) - y;
        sum          = t;
    }
    d->partial_sum = sum * d->dx;
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <dx> <n_threads>\n", argv[0]);
        return EXIT_FAILURE;
    }

    long double dx = strtold(argv[1], NULL);
    int k          = atoi(argv[2]);
    if (dx <= 0.0L || k <= 0) {
        fprintf(stderr, "Incorrect arguments.\n");
        return EXIT_FAILURE;
    }

    long long N = (long long)(1.0L / dx);
    if (N < k) {
        k = (int)N;
    }

    pthread_t*    threads = malloc(sizeof(*threads) * k);
    thread_data_t* tdata  = malloc(sizeof(*tdata)  * k);
    if (!threads || !tdata) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    long long base = N / k;
    long long rem  = N % k;
    long long idx  = 0;

    for (int i = 0; i < k; ++i) {
        tdata[i].thread_id = i;
        tdata[i].dx        = dx;
        tdata[i].start_idx = idx;
        tdata[i].end_idx   = idx + base + (i < rem ? 1 : 0);
        tdata[i].partial_sum = 0.0L;
        idx = tdata[i].end_idx;

        if (pthread_create(&threads[i], NULL, compute_chunk, &tdata[i]) != 0) {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    }

    long double total = 0.0L;
    for (int i = 0; i < k; ++i) {
        pthread_join(threads[i], NULL);
        total += tdata[i].partial_sum;
    }

    printf("Approximation: pi = %.15Lf\n", total);

    free(threads);
    free(tdata);
    return EXIT_SUCCESS;
}

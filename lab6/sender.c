#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define FIFO_REQ "/tmp/fifo_req"
#define FIFO_RESP "/tmp/fifo_resp"

double f(double x) {
    return 4.0 / (x * x + 1.0);
}

double integral(double a, double b, double h) {
    double sum = 0.0;
    for (double x = a; x < b; x += h) {
        sum += f(x) * h;
    }
    return sum;
}

int main() {
    double a, b, h;
    printf("Enter start of interval a: ");
    scanf("%lf", &a);
    printf("Enter end of interval b: ");
    scanf("%lf", &b);
    printf("Enter integrating step (h): ");
    scanf("%lf", &h);
    
    mkfifo(FIFO_REQ, 0666);
    mkfifo(FIFO_RESP, 0666);
    
    int fd_req = open(FIFO_REQ, O_WRONLY);
    if (fd_req < 0) {
        perror("open fifo_req");
        exit(EXIT_FAILURE);
    }
    
    write(fd_req, &a, sizeof(double));
    write(fd_req, &b, sizeof(double));
    write(fd_req, &h, sizeof(double));
    close(fd_req);
    
    int fd_resp = open(FIFO_RESP, O_RDONLY);
    if (fd_resp < 0) {
        perror("open fifo_resp");
        exit(EXIT_FAILURE);
    }
    double result;
    read(fd_resp, &result, sizeof(double));
    close(fd_resp);
    
    printf("Intergral on interval [%.6f, %.6f] equals: %.12f\n", a, b, result);
    return 0;
}

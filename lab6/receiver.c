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
    int fd_req = open(FIFO_REQ, O_RDONLY);
    if (fd_req < 0) {
        perror("open fifo_req");
        exit(EXIT_FAILURE);
    }
    
    double a, b, h;

    read(fd_req, &a, sizeof(double));
    read(fd_req, &b, sizeof(double));
    read(fd_req, &h, sizeof(double));
    close(fd_req);
    
    double result = integral(a, b, h);
    
    int fd_resp = open(FIFO_RESP, O_WRONLY);
    if (fd_resp < 0) {
        perror("open fifo_resp");
        exit(EXIT_FAILURE);
    }
    write(fd_resp, &result, sizeof(double));
    close(fd_resp);
    
    return 0;
}

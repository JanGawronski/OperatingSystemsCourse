#include<stdio.h>

#ifndef DYNAMIC
#include "collatz.h"
#endif

#ifdef DYNAMIC
#include <dlfcn.h>
#endif

int main() {
    #ifdef DYNAMIC
    void *libcollatz = dlopen("./libcollatz.so", RTLD_LAZY);
    if(!libcollatz){/*error*/}

    int (*test_collatz_convergence)();
    test_collatz_convergence = (int (*)())dlsym(libcollatz, "test_collatz_convergence");

    if(dlerror() != NULL){/*error*/}
    #endif

    int max_iter = 100;
    int steps[max_iter];

    int iter = test_collatz_convergence(12, max_iter, steps);

    if (iter > 0) {
        printf("Took %d steps to get to 1\n", iter);
        for (int i = 0; i < iter; i++) {
            printf("%d\n", steps[i]);
        }
    } else {
        printf("Couldn't get to 1 in %d steps\n", max_iter);
    }

}
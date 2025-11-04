#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

static inline void locked_add_1(int *ptr)
{
    asm volatile(   "lock; addl $1,%0\n\t"
                    : "+m"(*ptr)
                    :
                    : "memory"
                    );
}

void sigbus_handler(int signum) {
    if (signum == SIGBUS) {
        fprintf(stderr, "Split lock is disallowed: Caught SIGBUS (Bus Error)!\n");
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv)
{
    int cache_line_size = 64;
    unsigned char *buffer;
    int *int_ptr;
    struct sigaction sa;

    sa.sa_handler = sigbus_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGBUS, &sa, NULL) == -1) {
        fprintf(stderr,"Error registering SIGBUS handler");
        return EXIT_FAILURE;
    }

    /* allocate a cache_line_size aligned memory */
    buffer = (unsigned char *) aligned_alloc(cache_line_size, 2 * cache_line_size);

    /*
     * Increment the pointer by cache_line_size - 1, making it 4-byte int_ptr that
     * across two cache line
     */
    int_ptr = (int *) (buffer + cache_line_size - 1);

    locked_add_1(int_ptr);

    fprintf(stdout, "Split lock is allowed\n");
    return EXIT_SUCCESS;
}

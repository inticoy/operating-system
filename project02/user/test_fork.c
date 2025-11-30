/* 
    (c)splab. ELE3021(OS) Project02 Testcode
*/

#include "kernel/types.h"
#include "user/user.h"
#include "user/thread.h"

#define NUM_THREAD 5
int threads[NUM_THREAD];
int status; // for test#1, test#3

// test#3
void
thread_fork(void *arg1, void *arg2)
{
    uint64 num = (uint64)arg1;
    int pid;

    printf("Thread %lu start\n", num);
    pid = fork();
    if (pid < 0) {
        printf("Fork error on thread %lu\n", num);
        exit(1);
    }

    if (pid == 0) {
        printf("Child of thread %lu start\n", num);
        sleep(10);
        status = 3;
        printf("Child of thread %lu end\n", num);
        exit(0);
    }
    else {
        status = 2;
        if (wait(0) == -1) {
            printf("Thread %lu lost their child\n", num);
            exit(1);
        }
    }
    printf("Thread %lu end\n", num);
    exit(0);
}

int
main(int argc, char *argv[])
{
    int i;
    printf("\n[TEST#3]\n");
    for (i = 0; i < NUM_THREAD; i++) {
        threads[i] = thread_create(thread_fork, (void *)(uint64)i, 0);
    }
    for (i = 0; i < NUM_THREAD; i++) {
        int ret = thread_join();
        if (ret < 0) {
            printf("Thread %d join failed\n", i);
            exit(1);
        }
    }
    if (status != 2) {
        if (status == 3) {
            printf("TEST#3 Failed: Child process referenced parent's memory\n");
        }
        else {
            printf("TEST#3 Failed: Unexpected status %d\n", status);
        }
        exit(1);
    }
    printf("TEST#3 Passed\n");
    return 0;
}
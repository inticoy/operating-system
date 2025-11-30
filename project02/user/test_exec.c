/* 
    (c)splab. ELE3021(OS) Project02 Testcode
*/

#include "kernel/types.h"
#include "user/user.h"
#include "user/thread.h"

#define NUM_THREAD 5
int threads[NUM_THREAD];

int status; // for test#1, test#3
int expected[NUM_THREAD]; // for test#2

void
thread_exec(void *arg1, void *arg2)
{
    uint64 num = (uint64)arg1;
    printf("Thread %lu start\n", num);
    if (num == 0) {
        sleep(1);
        char *pname = "/thread_fcn";
        char *args[3] = {pname, "0", 0};
        printf("Executing...\n");
        exec(pname, args);
    }
    else {
        sleep(20);
    }
    printf("Thread %lu end\n", num);
    exit(0);
}

int
main(int argc, char *argv[])
{
    int i, pid;
    printf("\n[TEST#6]\n");
    pid = fork();

    if (pid < 0) {
        printf("Fork error\n");
        exit(1);
    } else if (pid == 0) {
        for (i = 0; i < NUM_THREAD; i++) {
            threads[i] = thread_create(thread_exec, (void *)(uint64)i, (void *)(uint64)0);
        }
        for (i = 0; i < NUM_THREAD; i++) {
            int ret = thread_join();
            if (ret < 0) {
                printf("Thread %d join failed\n", i);
                exit(1);
            }
        }
    } else {
        sleep(30);
        wait(0);
    }

    printf("TEST#6 Passed\n");

    printf("\nAll tests passed. Great job!!\n");
    return 0;
}
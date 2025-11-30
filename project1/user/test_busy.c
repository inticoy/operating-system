#include "kernel/types.h"
#include "user/user.h"

#define N 4

void
busy(int id) {
  int i;
  printf("Process %d: start busy work\n", id);
  for(i = 0; i < 2000000000; i++) {
    asm volatile("");
  }
  printf("Process %d: done\n", id);
}

int
main(void) {
  int i, pid;

  for(i = 1; i <= N; i++) {
    pid = fork();
    if(pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if(pid == 0) {
      busy(i);
      exit(0);
    }
  }

  for(i = 0; i < N; i++) {
    wait(0);
  }

  exit(0);
}

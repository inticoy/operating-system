#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int pid = fork();

  if (pid == 0) {
    for (;;) {
      printf("Child\n");
      yield();
    }
  } else if (pid > 0) {
    for (;;) {
      printf("Parent\n");
      yield();
    }
    wait(0);
  }

  return 0;
}
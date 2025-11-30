#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  printf("ticks = %d\n", uptime());
  if (mlfqmode() < 0)
    printf("mlfqmode failed\n");
  else
    printf("mlfqmode succeeded\n");
  printf("ticks = %d\n", uptime());
  return 0;
}
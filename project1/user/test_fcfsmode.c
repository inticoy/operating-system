#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  printf("ticks = %d\n", uptime());
  if (fcfsmode() < 0)
    printf("fcfsmode failed\n");
  else
    printf("fcfsmode succeeded\n");
  printf("ticks = %d\n", uptime());
  return 0;
}
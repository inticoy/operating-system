#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "kernel/param.h"
#include "user/user.h"

#define MAXTHREAD NPROC

static struct address {
  void *raw;
  void *stack;
} addr[MAXTHREAD];

void add_addr(void *raw, void *stack) {
  for (int i = 0; i < MAXTHREAD; i++) {
    if (addr[i].raw == 0) {
      addr[i].raw = raw;
      addr[i].stack = stack;
      return;
    }
  }
}

void *pop_addr(void *stack) {
	for (int i = 0; i < MAXTHREAD; i++) {
		if (addr[i].stack == stack) {
			void *raw = addr[i].raw;
			addr[i].raw = 0;
			addr[i].stack = 0;
			return raw;
		}
	}
  return 0;
}

int thread_create(void (*start_routine)(void *, void *), void *arg1, void *arg2) 
{
  void *raw;
  void *stack;
  int tid;
  
  raw = malloc(2 * PGSIZE);
  if (raw == 0)
	  return -1;
  stack = (void *)(((uint64)raw + PGSIZE - 1) & ~(PGSIZE - 1));
  add_addr(raw, stack);
  tid = clone(start_routine, arg1, arg2, stack);
  if (tid < 0) {
    free(raw);
    return -1;
  }
  return tid;
}

int thread_join(void) 
{
  void *raw;
	void *stack;
	int tid;
	
	tid = join(&stack);
	if (tid < 0) {
		printf("thread_join failed\n");
		return -1;
	}
  raw = pop_addr(stack);
  if (raw == 0) {
    printf("thread_join failed\n");
    return -1;
  }
  free(raw);
	return tid;
}
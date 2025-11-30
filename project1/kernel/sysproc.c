#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "sched.h"

extern struct schedstate schedstate;
extern struct proc proc[NPROC];

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// switch to FCFS scheduling mode
uint64
sys_fcfsmode(void)
{
  acquire(&schedstate.lock);
  if (schedstate.policy == SCHED_FCFS){
    release(&schedstate.lock);
    printf("error: already in FCFS mode\n");
    return -1;
  }
  schedstate.policy = SCHED_FCFS;
  release(&schedstate.lock);
  
  push_off();
  acquire(&tickslock);
  ticks = 0;
  release(&tickslock);
  pop_off();
  
  yield();
  return 0;
}

// switch to MLFQ scheduling mode
uint64
sys_mlfqmode(void)
{
  acquire(&schedstate.lock);
  if (schedstate.policy == SCHED_MLFQ){
    release(&schedstate.lock);
    printf("error: already in MLFQ mode\n");
    return -1;
  }
  schedstate.policy = SCHED_MLFQ;
  release(&schedstate.lock);

  push_off();
  acquire(&tickslock);
  ticks = 0;
  release(&tickslock);
  pop_off();

  yield();
  return 0;
}

// wrapper for yield system call
uint64
sys_yield(void)
{
  yield();
  return 0;
}

uint64
sys_getlev(void)
{
  int policy;

  acquire(&schedstate.lock);
  policy = schedstate.policy;
  release(&schedstate.lock);
  if (policy != SCHED_MLFQ)
    return 99;
  return myproc()->level;
}

uint64
sys_setpriority(void)
{
  struct proc *p;
  int pid;
  int priority;

  argint(0, &pid);
  argint(1, &priority);
  if (priority < 0 || priority > 3)
    return -2;
  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->pid == pid) {
      p->priority = priority;
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}
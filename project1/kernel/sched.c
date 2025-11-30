#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "sched.h"

const int MLFQ_QUANTUM[3] = {1,3,5};

struct schedstate schedstate;
struct mlfqstate mlfq;

extern struct proc proc[NPROC];

void
schedstateinit(void) {
  initlock(&schedstate.lock, "schedstate");
  schedstate.policy = SCHED_FCFS;
}

void
mlfqstateinit(void) {
  struct queue *q;
  
  initlock(&mlfq.lock, "mlfq");
  for(q = mlfq.rrq; q < &mlfq.rrq[NRRQ]; q++) {
    q->head = 0;
    q->tail = 0;
  }
  for(q = mlfq.pq; q < &mlfq.pq[NPQ]; q++) {
    q->head = 0;
    q->tail = 0;
  }  
}

void
fcfs_scheduler(struct cpu *c)
{
  struct proc *p;
  struct proc *min_p;
  int policy;

  for (;;){
    // The most recent process to run may have had interrupts
    // turned off; enable them to avoid a deadlock if all
    // processes are waiting.
    intr_on();
    
    min_p = 0;
    for(p = proc; p < &proc[NPROC]; p++) {
      acquire(&p->lock);
      if((p->state == RUNNABLE) && (min_p == 0 || p->pid < min_p->pid))
        min_p = p;
      release(&p->lock);
    }

    if (min_p != 0) {
      acquire(&schedstate.lock);
      policy = schedstate.policy;
      release(&schedstate.lock);
      if (policy != SCHED_FCFS)
        return;
      
      acquire(&min_p->lock);
      if (min_p->state == RUNNABLE) {
        // Switch to chosen process.  It is the process's job
        // to release its lock and then reacquire it
        // before jumping back to us.
        min_p->state = RUNNING;
        c->proc = min_p;
        swtch(&c->context, &min_p->context);
  
        // Process is done running for now.
        // It should have changed its p->state before coming back.
        c->proc = 0;
      }
      release(&min_p->lock); 
    }
    else {
      // nothing to run; stop running on this core until an interrupt.
      intr_on();
      asm volatile("wfi");
    }
  }
}

void
mlfq_scheduler(struct cpu *c) {
  struct proc *p;
  int policy;

  acquire(&mlfq.lock);
  for (int i = 0; i < NRRQ; i++) {
    mlfq.rrq[i].head = 0;
    mlfq.rrq[i].tail = 0;
  }
  for (int i = 0; i < NPQ; i++) {
    mlfq.pq[i].head = 0;
    mlfq.pq[i].tail = 0;
  }
  release(&mlfq.lock);

  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if(p->state == RUNNABLE) {
      p->level = 0;
      p->ticks = 0;
      p->priority = 3;
      mlfq_push(p);
    }
    release(&p->lock);
  }

  for(;;){
    // The most recent process to run may have had interrupts
    // turned off; enable them to avoid a deadlock if all
    // processes are waiting.
    intr_on();

    acquire(&schedstate.lock);
    policy = schedstate.policy;
    release(&schedstate.lock);
    if (policy != SCHED_MLFQ)
      return;

    p = mlfq_pop();
    if (p != 0) {
      // printf("ticks = %d\tpid = %d\tname = %s\tlv = %d\tticks = %d\tpriority = %d\n", ticks, p->pid, p->name, p->level, p->ticks, p->priority);

      acquire(&p->lock);
      if(p->state == RUNNABLE) {
        // Switch to chosen process.  It is the process's job
        // to release its lock and then reacquire it
        // before jumping back to us.
        p->state = RUNNING;
        c->proc  = p;
        swtch(&c->context, &p->context);

        // Process is done running for now.
        // It should have changed its p->state before coming back.
        c->proc  = 0;
        
        // If the process is still RUNNABLE, push it back to the queue.
        if(p->state == RUNNABLE)
          mlfq_push(p);
      }
      release(&p->lock);
    }
    else {
      // nothing to run; stop running on this core until an interrupt.
      asm volatile("wfi");
      continue;
    }
  }
}

void
mlfq_boost(void) {
  struct proc *p;
  
  acquire(&mlfq.lock);
  for (int i = 0; i < NRRQ; i++) {
    mlfq.rrq[i].head = 0;
    mlfq.rrq[i].tail = 0;
  }
  for (int i = 0; i < NPQ; i++) {
    mlfq.pq[i].head = 0;
    mlfq.pq[i].tail = 0;
  }
  release(&mlfq.lock);

  for (p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    p->level = 0;
    p->ticks = 0;
    p->priority = 3;
    if(p->state == RUNNABLE)
      mlfq_push(p);
    release(&p->lock);
  }
}

// please call after getting process's spinlock.
void
mlfq_push(struct proc *p)
{
  struct queue *q;

  acquire(&mlfq.lock);
  if (p->ticks >= MLFQ_QUANTUM[p->level]) {
    p->ticks = 0;
    if (p->level < NRRQ)
      p->level++;
    else if (p->priority > 0)
      p->priority--;  
  }
  
  q = (p->level < 2) ? &mlfq.rrq[p->level] : &mlfq.pq[p->priority];
  if (q->tail == 0) {
    q->head = q->tail = p;
  } else {
    q->tail->next = p;
    q->tail = p;
  }
  p->next = 0;
  release(&mlfq.lock);
}

struct proc *
mlfq_pop(void)
{
  struct queue *q;
  struct proc *p;
  int i;
  
  acquire(&mlfq.lock);
  for (i = 0; i < NRRQ; i++) {
    q = &mlfq.rrq[i];
    p = queue_pop(q);
    if (p) {
      release(&mlfq.lock);
      return p;
    }
  }
  for (i = NPQ - 1; i >= 0; i--){
    q = &mlfq.pq[i];
    p = queue_pop(q);
    if (p) {
      release(&mlfq.lock);
      return p;  
    }
  }
  release(&mlfq.lock);
  return 0;
}

// please call after getting queue's spinlock.
struct proc *
queue_pop(struct queue *q)
{
  struct proc *p;

  if (q->head != 0) {
    p = q->head;
    q->head = p->next;
    if (q->head == 0)
      q->tail = 0;
    p->next = 0;
    return p;
  }
  return 0;
}
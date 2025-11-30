#define SCHED_FCFS  0   // First‑Come, First‑Served
#define SCHED_MLFQ  1   // Multi‑Level Feedback Queue

#define NRRQ 2
#define NPQ 4

struct schedstate {
  struct spinlock lock;
  volatile int    policy;
};

struct queue {
  struct proc *head;   // Head of the queue
  struct proc *tail;   // Tail of the queue
};

struct mlfqstate {
  struct spinlock lock;
  struct queue    rrq[NRRQ];
  struct queue    pq[NPQ];
};

extern struct schedstate schedstate;
extern struct mlfqstate mlfq;

void schedstateinit(void);
void mlfqstateinit(void);

void mlfq_scheduler(struct cpu *c);
void fcfs_scheduler(struct cpu *c);

void mlfq_boost(void);
void mlfq_push(struct proc *p);
struct proc *mlfq_pop(void);

struct proc *queue_pop(struct queue *q);
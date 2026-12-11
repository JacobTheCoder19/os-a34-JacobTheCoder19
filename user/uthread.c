// ADDED THIS FOR FINAL ASSIGNMENT :D
#include "kernel/types.h"
#include "user/user.h"

#define MAX_THREADS 8
#define STACK_SIZE  8192

struct mutex { int locked; };

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
};

#define UNUSED   0
#define RUNNABLE 1
#define RUNNING  2
#define EXITED   3

struct thread {
  struct context ctx;
  int state;
  char stack[STACK_SIZE];
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAX_THREADS];
static int current;

extern void thread_switch(struct context *old, struct context *new);
void thread_exit(void);  // forward declaration

static void thread_start(void) {
  threads[current].fn(threads[current].arg);
  thread_exit();
}

void thread_init(void) {
  threads[0].state = RUNNING;
  current = 0;
}

int thread_create(void (*fn)(void *), void *arg) {
  for (int i = 1; i < MAX_THREADS; i++) {
    if (threads[i].state == UNUSED) {
      threads[i].state = RUNNABLE;
      threads[i].fn = fn;
      threads[i].arg = arg;
      char *sp = threads[i].stack + STACK_SIZE;
      sp = (char *)((uint64)sp & ~15);
      threads[i].ctx.sp = (uint64)sp;
      threads[i].ctx.ra = (uint64)thread_start;
      return i;
    }
  }
  return -1;
}

void thread_yield(void) {
  int next = -1;
  for (int i = 1; i <= MAX_THREADS; i++) {
    int id = (current + i) % MAX_THREADS;
    if (threads[id].state == RUNNABLE) {
      next = id;
      break;
    }
  }
  if (next == -1) return;

  int old = current;
  current = next;
  threads[old].state = (threads[old].state == RUNNING) ? RUNNABLE : threads[old].state;
  threads[next].state = RUNNING;
  thread_switch(&threads[old].ctx, &threads[next].ctx);
}

void thread_exit(void) {
  threads[current].state = EXITED;
  thread_yield();
  exit(0);
}

int thread_join(int tid) {
  if (tid < 0 || tid >= MAX_THREADS) return -1;
  if (tid == current) return -1;
  if (threads[tid].state == UNUSED) return -1;

  while (threads[tid].state != EXITED) {
    thread_yield();
  }
  threads[tid].state = UNUSED;
  return 0;
}

int thread_self(void) {
  return current;
}

void mutex_lock(struct mutex *m) {
  while (__sync_lock_test_and_set(&m->locked, 1)) {
    thread_yield();
  }
}

void mutex_unlock(struct mutex *m) {
  __sync_lock_release(&m->locked);
}

void worker(void *arg) {
  int id = thread_self();
  printf("thread %d starting, arg=%d\n", id, (int)(uint64)arg);
  for (int i = 0; i < 3; i++) {
    printf("thread %d tick %d\n", id, i);
    thread_yield();
  }
  printf("thread %d done\n", id);
}

int main(void) {
  thread_init();
  int t1 = thread_create(worker, (void *)1);
  int t2 = thread_create(worker, (void *)2);
  thread_join(t1);
  thread_join(t2);
  printf("main done\n");
  exit(0);
}
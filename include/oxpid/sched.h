#ifndef OXPID_SCHED_H
#define OXPID_SCHED_H

#include <oxpid/types.h>

#define TASK_NAME_LEN 24
#define MAX_TASKS     16
#define KSTACK_SIZE   4096u

enum task_state {
    TASK_RUNNING  = 0,
    TASK_READY    = 1,
    TASK_SLEEPING = 2,
    TASK_ZOMBIE   = 3
};

/* Linux-inspired task descriptor */
struct task_struct {
    uint32_t        pid;
    char            name[TASK_NAME_LEN];
    enum task_state state;
    uint32_t       *esp;          /* Saved kernel stack pointer */
    void           *kstack_base;  /* Allocated kernel stack base */
    uint32_t        cpu_ticks;    /* Timer ticks accounted to this task */
    uint32_t        wake_tick;    /* Target PIT tick for sleeping tasks */
    struct task_struct *next;
};

struct task_info {
    uint32_t        pid;
    enum task_state state;
    uint32_t        cpu_ticks;
    char            name[TASK_NAME_LEN];
};

void     sched_init(void);
int      task_create(const char *name, void (*entry)(void));
void     schedule(void);
void     sched_yield(void);
void     sched_sleep_ms(uint32_t ms);
void     sched_tick(void);
void     sched_dump_tasks(void);
size_t   sched_snapshot(struct task_info *out, size_t max_count);
uint32_t sched_current_pid(void);

#endif /* OXPID_SCHED_H */

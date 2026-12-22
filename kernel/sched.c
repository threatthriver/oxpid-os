#include <oxpid/sched.h>
#include <oxpid/mm.h>
#include <oxpid/console.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>

extern void context_switch(uint32_t **old_esp, uint32_t *new_esp);

static struct task_struct  g_init_task;
static struct task_struct *g_current = NULL;
static struct task_struct *g_tasks[MAX_TASKS];
static uint32_t g_next_pid = 1;
static size_t   g_task_count = 0;

static void copy_name(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static const char *state_str(enum task_state st) {
    switch (st) {
        case TASK_RUNNING:  return "R (running)";
        case TASK_READY:    return "S (ready)";
        case TASK_SLEEPING: return "S (sleep)";
        case TASK_ZOMBIE:   return "Z (zombie)";
        default:            return "?";
    }
}

static void task_trampoline_exit(void) {
    g_current->state = TASK_ZOMBIE;
    for (;;) {
        schedule();
        __asm__ volatile ("hlt");
    }
}

void sched_init(void) {
    memset(&g_init_task, 0, sizeof(g_init_task));
    memset(g_tasks, 0, sizeof(g_tasks));

    g_init_task.pid = 0;
    copy_name(g_init_task.name, "swapper/0", TASK_NAME_LEN);
    g_init_task.state = TASK_RUNNING;
    g_init_task.esp = NULL;
    g_init_task.kstack_base = NULL;
    g_init_task.cpu_ticks = 0;
    g_init_task.wake_tick = 0;
    g_init_task.next = &g_init_task;

    g_current = &g_init_task;
    g_tasks[0] = &g_init_task;
    g_task_count = 1;
    g_next_pid = 1;
}

int task_create(const char *name, void (*entry)(void)) {
    struct task_struct *t;
    void *stack;
    uint32_t *sp;
    size_t slot = MAX_TASKS;

    for (size_t i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i] == NULL) {
            slot = i;
            break;
        }
    }
    if (slot == MAX_TASKS) {
        return -1;
    }

    t = (struct task_struct *)kmalloc(sizeof(struct task_struct));
    stack = kmalloc(KSTACK_SIZE);
    if (t == NULL || stack == NULL) {
        if (t != NULL) { kfree(t); }
        if (stack != NULL) { kfree(stack); }
        return -1;
    }

    memset(t, 0, sizeof(*t));
    t->pid = g_next_pid++;
    copy_name(t->name, name, TASK_NAME_LEN);
    t->state = TASK_READY;
    t->kstack_base = stack;

    /* Prepare initial kernel stack matching context_switch() pop order */
    sp = (uint32_t *)((uint8_t *)stack + KSTACK_SIZE);
    *(--sp) = (uint32_t)(uintptr_t)task_trampoline_exit; /* Return address if entry exits */
    *(--sp) = (uint32_t)(uintptr_t)entry;                /* Initial EIP popped by ret */
    *(--sp) = 0; /* ebp */
    *(--sp) = 0; /* ebx */
    *(--sp) = 0; /* esi */
    *(--sp) = 0; /* edi */
    t->esp = sp;

    /* Insert into circular run queue */
    t->next = g_current->next;
    g_current->next = t;

    g_tasks[slot] = t;
    g_task_count++;
    return (int)t->pid;
}

void sched_tick(void) {
    uint32_t now = timer_ticks();
    if (g_current == NULL) {
        return;
    }
    g_current->cpu_ticks++;

    /* Wake any sleeping tasks whose deadline has passed */
    for (size_t i = 0; i < MAX_TASKS; i++) {
        struct task_struct *t = g_tasks[i];
        if (t != NULL && t->state == TASK_SLEEPING && now >= t->wake_tick) {
            t->state = TASK_READY;
        }
    }
}

void schedule(void) {
    struct task_struct *prev = g_current;
    struct task_struct *cand;

    if (prev == NULL || prev->next == prev) {
        return;
    }

    cand = prev->next;
    while (cand != prev) {
        if (cand->state == TASK_READY) {
            break;
        }
        cand = cand->next;
    }

    if (cand == prev || cand->state != TASK_READY) {
        return;
    }

    if (prev->state == TASK_RUNNING) {
        prev->state = TASK_READY;
    }
    cand->state = TASK_RUNNING;
    g_current = cand;

    context_switch(&prev->esp, cand->esp);
}

void sched_yield(void) {
    schedule();
}

void sched_sleep_ms(uint32_t ms) {
    uint32_t delta = ms / 10u; /* 100 Hz PIT => 10 ms per tick */
    if (delta == 0) {
        delta = 1;
    }
    g_current->wake_tick = timer_ticks() + delta;
    g_current->state = TASK_SLEEPING;
    schedule();
}

size_t sched_snapshot(struct task_info *out, size_t max_count) {
    size_t n = 0;
    for (size_t i = 0; i < MAX_TASKS && n < max_count; i++) {
        struct task_struct *t = g_tasks[i];
        if (t == NULL) {
            continue;
        }
        out[n].pid = t->pid;
        out[n].state = t->state;
        out[n].cpu_ticks = t->cpu_ticks;
        copy_name(out[n].name, t->name, TASK_NAME_LEN);
        n++;
    }
    return n;
}

uint32_t sched_current_pid(void) {
    return g_current ? g_current->pid : 0;
}

void sched_dump_tasks(void) {
    kprintf("PID   STATE        TICKS   NAME\n");
    kprintf("----------------------------------------\n");
    for (size_t i = 0; i < MAX_TASKS; i++) {
        struct task_struct *t = g_tasks[i];
        if (t == NULL) {
            continue;
        }
        kprintf("%u     %s   %u       %s\n",
                t->pid, state_str(t->state), t->cpu_ticks, t->name);
    }
}

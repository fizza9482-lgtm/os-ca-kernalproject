#include "os_modules.h"

typedef enum { P_UNUSED = 0, P_READY, P_RUNNING, P_TERMINATED } pstate_t;
typedef struct { int id; pstate_t state; int priority; int burst_left; } pcb_t;

static pcb_t pcb_table[MAX_PROCS];
static int ready_q[MAX_PROCS];
static int rq_count = 0;

static pcb_t *find_pcb(int id) {
    for (int i = 0; i < MAX_PROCS; i++) {
        if (pcb_table[i].state != P_UNUSED && pcb_table[i].id == id) return &pcb_table[i];
    }
    return 0;
}

static void rq_remove_at(int pos) {
    for (int i = pos; i < rq_count - 1; i++) ready_q[i] = ready_q[i + 1];
    rq_count--;
}

static void rq_remove_id(int id) {
    for (int i = 0; i < rq_count; i++) if (ready_q[i] == id) { rq_remove_at(i); return; }
}

void process_set_params(int id, int priority, int burst) {
    pcb_t *p = find_pcb(id);
    if (p) { p->priority = priority; p->burst_left = burst; }
}

int create_process_id(int id) {
    if (find_pcb(id)) return -1;
    for (int i = 0; i < MAX_PROCS; i++) {
        if (pcb_table[i].state == P_UNUSED) {
            pcb_table[i].id = id; pcb_table[i].state = P_READY;
            pcb_table[i].priority = 5; pcb_table[i].burst_left = 10;
            ready_q[rq_count++] = id;
            printf("[PROC] created PID %d (READY)\n", id);
            return 0;
        }
    }
    return -1;
}

int schedule_process(int algorithm) {
    if (rq_count == 0) return -1;
    int pos = 0;
    if (algorithm == SCHED_PRIORITY) {
        for (int i = 1; i < rq_count; i++)
            if (find_pcb(ready_q[i])->priority < find_pcb(ready_q[pos])->priority) pos = i;
    }
    int id = ready_q[pos];
    rq_remove_at(pos);
    pcb_t *p = find_pcb(id);
    p->state = P_RUNNING;
    int run = p->burst_left;
    if (algorithm == SCHED_RR && run > TIME_QUANTUM) run = TIME_QUANTUM;
    p->burst_left -= run;
    printf("[SCHED] PID %d ran %d units (left %d)\n", id, run, p->burst_left);
    if (p->burst_left <= 0) terminate_process(id);
    else { p->state = P_READY; ready_q[rq_count++] = id; }
    return id;
}

int terminate_process(int id) {
    pcb_t *p = find_pcb(id);
    if (!p) return -1;
    p->state = P_TERMINATED;
    rq_remove_id(id);
    deallocate_memory(id);
    printf("[PROC] PID %d TERMINATED, resources released\n", id);
    p->state = P_UNUSED;
    return 0;
}

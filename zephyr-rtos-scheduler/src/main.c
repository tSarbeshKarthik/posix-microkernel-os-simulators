/*
 * Zephyr RTOS Multi-Threaded Producer-Worker Scheduler Benchmark
 * Author : Sarbesh Karthik T
 *
 * One producer thread releases bursts of jobs (variable CPU demand) into a
 * message queue and signals a counting semaphore. Two worker threads take
 * jobs, execute them (CPU-bound) and log START / DONE records.
 * Parameters can be overridden at build time with -DEXTRA_CFLAGS="-D...".
 */
#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#ifndef WORKER1_PRIO
#define WORKER1_PRIO 5
#endif
#ifndef WORKER2_PRIO
#define WORKER2_PRIO 5
#endif
#ifndef PRODUCER_PRIO
#define PRODUCER_PRIO 1
#endif
#ifndef BURSTS
#define BURSTS 5
#endif
#ifndef JOBS_PER_BURST
#define JOBS_PER_BURST 4
#endif
#ifndef BURST_GAP_MS
#define BURST_GAP_MS 320
#endif

#define QUEUE_DEPTH 24
#define STACK_BYTES 2048
#define TOTAL_JOBS  (BURSTS * JOBS_PER_BURST)

struct task {
    uint32_t id;
    uint32_t release_ms;
    uint32_t cpu_ms;
};

/* CPU demand pattern (ms) repeated across jobs */
static const uint32_t demand[JOBS_PER_BURST] = { 40, 100, 60, 80 };

K_MSGQ_DEFINE(task_q, sizeof(struct task), QUEUE_DEPTH, 4);
K_SEM_DEFINE(task_sem, 0, QUEUE_DEPTH);
K_MUTEX_DEFINE(stat_lock);
K_SEM_DEFINE(all_done, 0, 1);

static uint32_t done_cnt, sum_wait, sum_tat;
static uint32_t per_worker[2];

static void spin_ms(uint32_t ms)
{
    while (ms--) {
        k_busy_wait(1000);
    }
}

static void worker(void *name_p, void *idx_p, void *unused)
{
    const char *name = name_p;
    int idx = (int)(intptr_t)idx_p;
    struct task t;
    ARG_UNUSED(unused);

    while (1) {
        k_sem_take(&task_sem, K_FOREVER);
        if (k_msgq_get(&task_q, &t, K_NO_WAIT) != 0) {
            continue;
        }
        uint32_t t0 = k_uptime_get_32();
        printk("[%5u ms] %s  START  T%02u (cpu=%3u ms)\n",
               t0, name, t.id, t.cpu_ms);
        spin_ms(t.cpu_ms);
        uint32_t t1 = k_uptime_get_32();
        uint32_t wait = t0 - t.release_ms;
        uint32_t tat = t1 - t.release_ms;
        printk("[%5u ms] %s  DONE   T%02u | wait=%4u ms  tat=%4u ms\n",
               t1, name, t.id, wait, tat);

        k_mutex_lock(&stat_lock, K_FOREVER);
        sum_wait += wait;
        sum_tat += tat;
        per_worker[idx]++;
        done_cnt++;
        if (done_cnt == TOTAL_JOBS) {
            k_sem_give(&all_done);
        }
        k_mutex_unlock(&stat_lock);
    }
}

static void producer(void *a, void *b, void *c)
{
    uint32_t id = 0;
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    for (int burst = 0; burst < BURSTS; burst++) {
        for (int i = 0; i < JOBS_PER_BURST; i++, id++) {
            struct task t = {
                .id = id,
                .release_ms = k_uptime_get_32(),
                .cpu_ms = demand[i],
            };
            if (k_msgq_put(&task_q, &t, K_NO_WAIT) == 0) {
                k_sem_give(&task_sem);
                printk("[%5u ms] producer RELEASE T%02u\n",
                       t.release_ms, t.id);
            }
        }
        k_msleep(BURST_GAP_MS);
    }
}

K_THREAD_STACK_DEFINE(w1_stack, STACK_BYTES);
K_THREAD_STACK_DEFINE(w2_stack, STACK_BYTES);
K_THREAD_STACK_DEFINE(p_stack, STACK_BYTES);
static struct k_thread w1_tcb, w2_tcb, p_tcb;

int main(void)
{
    printk("=== Zephyr RTOS Scheduler Benchmark (native_sim) ===\n");
    printk("Prio  worker-1=%d  worker-2=%d  producer=%d (lower = higher)\n",
           WORKER1_PRIO, WORKER2_PRIO, PRODUCER_PRIO);
    printk("Time slice = %d ms (0 = off)\n", CONFIG_TIMESLICE_SIZE);
    printk("Load  %d bursts x %d jobs, gap %d ms, demand 40/100/60/80 ms\n\n",
           BURSTS, JOBS_PER_BURST, BURST_GAP_MS);

    k_thread_create(&w1_tcb, w1_stack, K_THREAD_STACK_SIZEOF(w1_stack),
            worker, "worker-1", (void *)0, NULL, WORKER1_PRIO, 0, K_NO_WAIT);
    k_thread_name_set(&w1_tcb, "worker-1");

    k_thread_create(&w2_tcb, w2_stack, K_THREAD_STACK_SIZEOF(w2_stack),
            worker, "worker-2", (void *)1, NULL, WORKER2_PRIO, 0, K_NO_WAIT);
    k_thread_name_set(&w2_tcb, "worker-2");

    k_thread_create(&p_tcb, p_stack, K_THREAD_STACK_SIZEOF(p_stack),
            producer, NULL, NULL, NULL, PRODUCER_PRIO, 0, K_NO_WAIT);
    k_thread_name_set(&p_tcb, "producer");

    k_sem_take(&all_done, K_FOREVER);

    k_mutex_lock(&stat_lock, K_FOREVER);
    printk("\nSUMMARY jobs=%u worker-1=%u worker-2=%u "
           "avg_wait=%u.%02u ms avg_tat=%u.%02u ms\n",
           done_cnt, per_worker[0], per_worker[1],
           sum_wait / done_cnt, (sum_wait * 100 / done_cnt) % 100,
           sum_tat / done_cnt, (sum_tat * 100 / done_cnt) % 100);
    k_mutex_unlock(&stat_lock);
    return 0;
}

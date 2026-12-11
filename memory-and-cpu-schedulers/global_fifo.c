#include <stdio.h>
#include <stdlib.h>

#define PROCS     3
#define PER_PROC  3                      /* frames allotted to each process */
#define EMPTY     (-1)

typedef struct Frame {
    int owner;                           /* process that currently uses it */
    int page;
    int arrival;                         /* load time, used for FIFO       */
    struct Frame *next;
} Frame;

typedef struct Ref {
    int owner;
    int page;
    struct Ref *next;
} Ref;

static void *safeAlloc(size_t size)
{
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    return p;
}

static Ref *newRef(int owner, int page)
{
    Ref *r = safeAlloc(sizeof *r);
    r->owner = owner;
    r->page = page;
    r->next = NULL;
    return r;
}

static Frame *buildPool(int n)
{
    Frame *head = NULL, **tail = &head;
    for (int i = 0; i < n; i++) {
        Frame *f = safeAlloc(sizeof *f);
        f->owner = EMPTY;
        f->page = EMPTY;
        f->arrival = 0;
        f->next = NULL;
        *tail = f;
        tail = &f->next;
    }
    return head;
}

static Frame *lookup(Frame *f, int owner, int page)
{
    for (; f != NULL; f = f->next)
        if (f->owner == owner && f->page == page)
            return f;
    return NULL;
}

static Frame *vacant(Frame *f)
{
    for (; f != NULL; f = f->next)
        if (f->page == EMPTY)
            return f;
    return NULL;
}

static Frame *globalVictim(Frame *pool)
{
    Frame *victim = pool;
    for (Frame *f = pool; f != NULL; f = f->next)
        if (f->arrival < victim->arrival)
            victim = f;
    return victim;
}

int main(void)
{
    Ref *queue[PROCS] = { NULL };
    Ref *cursor[PROCS];
    Ref *mixed = NULL, **tail = &mixed;
    int lengths[PROCS];

    for (int p = 0; p < PROCS; p++) {
        Ref **t = &queue[p];
        printf("Enter the length of the reference string of P%d: ", p + 1);
        if (scanf("%d", &lengths[p]) != 1 || lengths[p] < 0)
            return 1;
        printf("Enter the reference string of P%d: ", p + 1);
        for (int i = 0; i < lengths[p]; i++) {
            int page;
            if (scanf("%d", &page) != 1 || page < 0)
                return 1;
            *t = newRef(p, page);
            t = &(*t)->next;
        }
        cursor[p] = queue[p];
    }

    for (int more = 1; more; ) {
        more = 0;
        for (int p = 0; p < PROCS; p++) {
            if (cursor[p] != NULL) {
                *tail = newRef(p, cursor[p]->page);
                tail = &(*tail)->next;
                cursor[p] = cursor[p]->next;
                more = 1;
            }
        }
    }

    int poolSize = PROCS * PER_PROC;
    Frame *pool = buildPool(poolSize);
    int clock = 0, faults = 0, total = 0;
    int procFaults[PROCS] = { 0 };
    int stolen[PROCS] = { 0 };

    printf("\nGlobal FIFO replacement : %d processes x %d frames = %d shared frames\n\n",
           PROCS, PER_PROC, poolSize);
    printf("Ref   Memory (owner:page)");
    printf("%*sPF\n", poolSize * 6 - 19, "");
    printf("----------------------------------------------------------------\n");

    for (Ref *r = mixed; r != NULL; r = r->next) {
        int missed = 0;
        Frame *slot = lookup(pool, r->owner, r->page);
        clock++;
        total++;
        if (slot == NULL) {
            missed = 1;
            faults++;
            procFaults[r->owner]++;
            slot = vacant(pool);
            if (slot == NULL) {
                slot = globalVictim(pool);
                if (slot->owner != r->owner)
                    stolen[slot->owner]++;
            }
            slot->owner = r->owner;
            slot->page = r->page;
            slot->arrival = clock;
        }
        printf("P%d:%-2d ", r->owner + 1, r->page);
        for (Frame *f = pool; f != NULL; f = f->next) {
            if (f->page == EMPTY)
                printf("  -   ");
            else
                printf("P%d:%-2d ", f->owner + 1, f->page);
        }
        if (missed)
            printf("%d\n", faults);
        else
            printf("-\n");
    }

    printf("----------------------------------------------------------------\n");
    for (int p = 0; p < PROCS; p++)
        printf("P%d : page faults = %d, frames lost to other processes = %d\n",
               p + 1, procFaults[p], stolen[p]);
    printf("Total Number of Page Faults: %d\n", faults);
    printf("Hit ratio: %.2f%%\n", 100.0 * (total - faults) / total);

    while (pool != NULL) {
        Frame *old = pool;
        pool = pool->next;
        free(old);
    }
    for (Ref *r = mixed; r != NULL; ) { Ref *o = r; r = r->next; free(o); }
    for (int p = 0; p < PROCS; p++)
        for (Ref *r = queue[p]; r != NULL; ) { Ref *o = r; r = r->next; free(o); }
    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define EMPTY (-1)

/* One physical frame given to the process */
typedef struct Frame {
    int page;              /* page held by this frame, EMPTY if vacant */
    int arrival;           /* clock value when the page was loaded  (FIFO) */
    int lastRef;           /* clock value of the latest reference   (LRU)  */
    int refs;              /* how many times the page was referenced (LFU) */
    struct Frame *next;
} Frame;

/* One entry of the reference string */
typedef struct Ref {
    int page;
    struct Ref *next;
} Ref;

/* A victim selector receives the frame list and the part of the
   reference string that has not been processed yet                   */
typedef Frame *(*Chooser)(Frame *, Ref *);

static int totalFrames = 0;     /* free frames in the system          */
static int needFrames  = 0;     /* frames allotted to the process (N) */
static int refLen      = 0;     /* length of the reference string     */
static Ref *refList    = NULL;

static void *safeAlloc(size_t size)
{
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    return p;
}

static void clearRefs(void)
{
    while (refList != NULL) {
        Ref *old = refList;
        refList = refList->next;
        free(old);
    }
    refLen = 0;
}

static Frame *buildFrames(int n)
{
    Frame *head = NULL, **tail = &head;
    for (int i = 0; i < n; i++) {
        Frame *f = safeAlloc(sizeof *f);
        f->page = EMPTY;
        f->arrival = f->lastRef = f->refs = 0;
        f->next = NULL;
        *tail = f;
        tail = &f->next;
    }
    return head;
}

static void destroyFrames(Frame *f)
{
    while (f != NULL) {
        Frame *old = f;
        f = f->next;
        free(old);
    }
}

static Frame *lookup(Frame *f, int page)
{
    for (; f != NULL; f = f->next)
        if (f->page == page)
            return f;
    return NULL;
}

static Frame *vacant(Frame *f)
{
    return lookup(f, EMPTY);
}

static Frame *byFIFO(Frame *frames, Ref *future)
{
    Frame *victim = frames;
    (void)future;
    for (Frame *f = frames; f != NULL; f = f->next)
        if (f->arrival < victim->arrival)
            victim = f;
    return victim;
}

static Frame *byLRU(Frame *frames, Ref *future)
{
    Frame *victim = frames;
    (void)future;
    for (Frame *f = frames; f != NULL; f = f->next)
        if (f->lastRef < victim->lastRef)
            victim = f;
    return victim;
}

static Frame *byLFU(Frame *frames, Ref *future)
{
    Frame *victim = frames;
    (void)future;
    for (Frame *f = frames; f != NULL; f = f->next) {
        if (f->refs < victim->refs ||
           (f->refs == victim->refs && f->arrival < victim->arrival))
            victim = f;
    }
    return victim;
}

static int stepsToNextUse(Ref *future, int page)
{
    int steps = 1;
    for (; future != NULL; future = future->next, steps++)
        if (future->page == page)
            return steps;
    return INT_MAX;
}

static Frame *byOptimal(Frame *frames, Ref *future)
{
    Frame *victim = NULL;
    int farthest = -1;
    for (Frame *f = frames; f != NULL; f = f->next) {
        int d = stepsToNextUse(future, f->page);
        if (d > farthest) {
            farthest = d;
            victim = f;
        }
    }
    return victim;
}

static int frameAreaWidth(void)
{
    int w = 3 * needFrames;
    return (w < 6) ? 6 : w;
}

static void showHeader(void)
{
    printf("Page ref    %-*s  PF\n", frameAreaWidth(), "Memory");
    printf("-----------------------------------------------\n");
}

static void showRow(int page, Frame *frames, int faults, int missed)
{
    printf("%5d       ", page);
    for (Frame *f = frames; f != NULL; f = f->next) {
        if (f->page == EMPTY)
            printf("  -");
        else
            printf("%3d", f->page);
    }
    printf("%*s", frameAreaWidth() - 3 * needFrames, "");
    if (missed)
        printf("  %d\n", faults);
    else
        printf("  -\n");
}

static int readInt(int *value)
{
    if (scanf("%d", value) == 1)
        return 1;
    scanf("%*[^\n]");
    return 0;
}

static void readInput(void)
{
    Ref **tail;
    clearRefs();
    needFrames = 0;

    printf("\nEnter the number of free frames: ");
    if (!readInt(&totalFrames) || totalFrames <= 0) {
        printf("Invalid number of free frames.\n");
        return;
    }
    printf("Enter the number of frames required by the process: ");
    if (!readInt(&needFrames) || needFrames <= 0 || needFrames > totalFrames) {
        printf("The process needs between 1 and %d frames.\n", totalFrames);
        needFrames = 0;
        return;
    }
    printf("Enter the length of the reference string: ");
    if (!readInt(&refLen) || refLen <= 0) {
        printf("Invalid reference string length.\n");
        refLen = 0;
        needFrames = 0;
        return;
    }

    printf("Enter the reference string: ");
    tail = &refList;
    for (int i = 0; i < refLen; i++) {
        int page;
        if (!readInt(&page) || page < 0) {
            printf("Pages must be non-negative integers.\n");
            clearRefs();
            needFrames = 0;
            return;
        }
        Ref *node = safeAlloc(sizeof *node);
        node->page = page;
        node->next = NULL;
        *tail = node;
        tail = &node->next;
    }
    printf("Input read successfully.\n");
}

static void simulate(const char *title, Chooser choose)
{
    int clock = 0, faults = 0;
    Frame *frames;

    if (needFrames <= 0 || refList == NULL) {
        printf("\nNo input available. Use option 1 first.\n");
        return;
    }

    frames = buildFrames(needFrames);
    printf("\n%s Page Replacement Algorithm\n\n", title);
    printf("The reference string: ");
    for (Ref *r = refList; r != NULL; r = r->next)
        printf("%d ", r->page);
    printf("\n\n");
    showHeader();

    for (Ref *r = refList; r != NULL; r = r->next) {
        int missed = 0;
        Frame *slot = lookup(frames, r->page);
        clock++;

        if (slot != NULL) {
            slot->refs++;
        } else {
            missed = 1;
            faults++;
            slot = vacant(frames);
            if (slot == NULL)
                slot = choose(frames, r->next);
            slot->page = r->page;
            slot->arrival = clock;
            slot->refs = 1;
        }
        slot->lastRef = clock;
        showRow(r->page, frames, faults, missed);
    }

    printf("-----------------------------------------------\n");
    printf("Total Number of Page Faults: %d\n", faults);
    printf("Total Number of Page Hits  : %d\n", refLen - faults);
    printf("Hit ratio : %.2f%%\n", 100.0 * (refLen - faults) / refLen);
    printf("Miss ratio: %.2f%%\n", 100.0 * faults / refLen);
    destroyFrames(frames);
}

int main(void)
{
    int option = 0;

    do {
        printf("\n===== PAGE REPLACEMENT ALGORITHMS =====\n");
        printf("1. READ_INPUT\n2. FIFO\n3. OPTIMAL\n4. LRU\n5. LFU\n6. EXIT\n");
        printf("Enter your option: ");
        if (!readInt(&option)) {
            printf("\nInvalid option.\n");
            option = 0;
            continue;
        }
        switch (option) {
        case 1: readInput();                      break;
        case 2: simulate("FIFO",    byFIFO);      break;
        case 3: simulate("OPTIMAL", byOptimal);   break;
        case 4: simulate("LRU",     byLRU);       break;
        case 5: simulate("LFU",     byLFU);       break;
        case 6: printf("\nExiting...\n");         break;
        default: printf("\nInvalid option.\n");
        }
    } while (option != 6);

    clearRefs();
    return 0;
}

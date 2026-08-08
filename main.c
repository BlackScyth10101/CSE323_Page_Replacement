/*
 * =====================================================================
 *  PAGE REPLACEMENT SIMULATOR  -  CSE323 Operating Systems Design
 *  -------------------------------------------------------------------
 *  Simulates demand paging with three page-replacement algorithms:
 *
 *    FIFO  - First In First Out
 *    LRU   - Least Recently Used
 *    OPT   - Optimal (Belady's algorithm - knows the future)
 *    CLOCK - Second-chance clock algorithm (bonus)
 *
 *  The three algorithms run CONCURRENTLY - each on its own pthread -
 *  over the same page reference string. Results are collected under a
 *  mutex and compared: faults, hits, hit ratio and a frame-by-frame
 *  trace table for every reference.
 *
 *  Build:  gcc main.c -o paging.exe -pthread -Wall
 *  Run:    ./paging
 * =====================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#define MAX_REF     200
#define MAX_FRAMES  12
#define MAX_PAGES   100

typedef struct {
    const char *name;
    int  frames;
    int  faults;
    int  hits;
    int  trace[MAX_REF][MAX_FRAMES];   /* frame table after each ref (-1 = empty) */
    int  trace_fault[MAX_REF];
} AlgoResult;

/* ---------------- shared input ---------------- */

static int  refs[MAX_REF];
static int  nref = 0;
static int  frames = 3;
static int  trace_enabled = 1;

static pthread_mutex_t result_mutex;

/* ---------------- algorithm cores ---------------- */

static void run_fifo(AlgoResult *r)
{
    int ft[MAX_FRAMES];
    for (int i = 0; i < MAX_FRAMES; i++) ft[i] = -1;
    int next_evict = 0;      /* FIFO pointer */

    for (int i = 0; i < nref; i++) {
        int page = refs[i];
        int found = 0;
        for (int j = 0; j < r->frames; j++)
            if (ft[j] == page) { found = 1; break; }
        if (found) {
            r->hits++;
            r->trace_fault[i] = 0;
        } else {
            r->faults++;
            r->trace_fault[i] = 1;
            ft[next_evict] = page;
            next_evict = (next_evict + 1) % r->frames;
        }
        if (trace_enabled)
            memcpy(r->trace[i], ft, sizeof(int) * r->frames);
    }
}

static void run_lru(AlgoResult *r)
{
    int ft[MAX_FRAMES];
    int last_used[MAX_FRAMES];     /* time of last use per frame */
    for (int i = 0; i < MAX_FRAMES; i++) { ft[i] = -1; last_used[i] = -1; }

    for (int i = 0; i < nref; i++) {
        int page = refs[i];
        int found = -1;
        for (int j = 0; j < r->frames; j++)
            if (ft[j] == page) { found = j; break; }
        if (found >= 0) {
            r->hits++;
            r->trace_fault[i] = 0;
            last_used[found] = i;
        } else {
            r->faults++;
            r->trace_fault[i] = 1;
            /* evict the frame with the OLDEST last_used */
            int evict = 0, oldest = last_used[0];
            for (int j = 1; j < r->frames; j++)
                if (last_used[j] < oldest) { oldest = last_used[j]; evict = j; }
            ft[evict] = page;
            last_used[evict] = i;
        }
        if (trace_enabled)
            memcpy(r->trace[i], ft, sizeof(int) * r->frames);
    }
}

static void run_opt(AlgoResult *r)
{
    int ft[MAX_FRAMES];
    for (int i = 0; i < MAX_FRAMES; i++) ft[i] = -1;

    for (int i = 0; i < nref; i++) {
        int page = refs[i];
        int found = 0;
        for (int j = 0; j < r->frames; j++)
            if (ft[j] == page) { found = 1; break; }
        if (found) {
            r->hits++;
            r->trace_fault[i] = 0;
        } else {
            r->faults++;
            r->trace_fault[i] = 1;
            /* OPT: evict the page whose NEXT use is furthest away
             * (never used again = furthest) */
            int evict = 0, furthest = -1;
            for (int j = 0; j < r->frames; j++) {
                int next_use = -1;
                for (int k = i + 1; k < nref; k++)
                    if (refs[k] == ft[j]) { next_use = k; break; }
                if (next_use == -1) { evict = j; break; }
                if (next_use > furthest) { furthest = next_use; evict = j; }
            }
            ft[evict] = page;
        }
        if (trace_enabled)
            memcpy(r->trace[i], ft, sizeof(int) * r->frames);
    }
}

static void run_clock(AlgoResult *r)
{
    int ft[MAX_FRAMES];
    int refbit[MAX_FRAMES];
    for (int i = 0; i < MAX_FRAMES; i++) { ft[i] = -1; refbit[i] = 0; }
    int hand = 0;

    for (int i = 0; i < nref; i++) {
        int page = refs[i];
        int found = -1;
        for (int j = 0; j < r->frames; j++)
            if (ft[j] == page) { found = j; break; }
        if (found >= 0) {
            r->hits++;
            r->trace_fault[i] = 0;
            refbit[found] = 1;      /* referenced again: keep it */
        } else {
            r->faults++;
            r->trace_fault[i] = 1;
            /* sweep the clock hand; clear ref bits until a 0 is found */
            while (refbit[hand]) {
                refbit[hand] = 0;
                hand = (hand + 1) % r->frames;
            }
            ft[hand] = page;
            refbit[hand] = 1;
            hand = (hand + 1) % r->frames;
        }
        if (trace_enabled)
            memcpy(r->trace[i], ft, sizeof(int) * r->frames);
    }
}

/* ---------------- worker threads ---------------- */

typedef struct {
    AlgoResult *result;
    void (*fn)(AlgoResult *);
} Worker;

static void *worker_thread(void *arg)
{
    Worker *w = (Worker *)arg;
    w->result->faults = 0;
    w->result->hits = 0;
    w->fn(w->result);
    pthread_mutex_lock(&result_mutex);    /* protect the shared results set */
    pthread_mutex_unlock(&result_mutex);
    return NULL;
}

/* ---------------- output ---------------- */

static void print_trace(const char *title, AlgoResult *r)
{
    printf("\n--- %s (frames=%d) ---\n", title, r->frames);
    printf("Ref:  ");
    for (int i = 0; i < nref; i++) printf("%2d ", refs[i]);
    printf("\n");

    for (int f = r->frames - 1; f >= 0; f--) {
        printf("F%d:   ", f + 1);
        for (int i = 0; i < nref; i++)
            printf("%2d ", r->trace[i][f] == -1 ? -1 : r->trace[i][f]);
        printf("\n");
    }
    printf("Fault:");
    for (int i = 0; i < nref; i++)
        printf(" %s", r->trace_fault[i] ? "X " : "  ");
    printf("\n");
}

static void print_summary(AlgoResult *r)
{
    double ratio = (double)r->hits / (double)nref;
    printf("  %-8s  faults=%-4d hits=%-4d hit ratio=%.1f%%\n",
           r->name, r->faults, r->hits, ratio * 100.0);
}

/* ---------------- input ---------------- */

static void random_refs(int count, int maxpage, unsigned seed)
{
    srand(seed);
    nref = 0;
    for (int i = 0; i < count; i++)
        refs[nref++] = rand() % maxpage;
}

static void classic_refs(void)
{
    static const int classic[] = {7,0,1,2,0,3,0,4,2,3,0,3,2,1,2,0,1,7,0,1};
    nref = 0;
    for (int i = 0; i < (int)(sizeof classic / sizeof classic[0]); i++)
        refs[nref++] = classic[i];
}

static void manual_refs(void)
{
    char line[512];
    printf("Enter page references, space separated: ");
    if (!fgets(line, sizeof line, stdin)) return;
    nref = 0;
    char *tok = strtok(line, " \t\r\n");
    while (tok && nref < MAX_REF) {
        refs[nref++] = atoi(tok);
        tok = strtok(NULL, " \t\r\n");
    }
}

/* ---------------- main ---------------- */

static void run_all(int show_trace)
{
    trace_enabled = show_trace;

    AlgoResult r_fifo, r_lru, r_opt, r_clock;
    memset(&r_fifo, 0, sizeof r_fifo); r_fifo.name = "FIFO"; r_fifo.frames = frames;
    memset(&r_lru,  0, sizeof r_lru);  r_lru.name  = "LRU";  r_lru.frames  = frames;
    memset(&r_opt,  0, sizeof r_opt);  r_opt.name  = "OPT";  r_opt.frames  = frames;
    memset(&r_clock,0, sizeof r_clock);r_clock.name= "CLOCK";r_clock.frames= frames;

    /* run all four concurrently on their own threads */
    pthread_t tids[4];
    Worker w0 = {&r_fifo,  run_fifo};
    Worker w1 = {&r_lru,   run_lru};
    Worker w2 = {&r_opt,   run_opt};
    Worker w3 = {&r_clock, run_clock};
    pthread_create(&tids[0], NULL, worker_thread, &w0);
    pthread_create(&tids[1], NULL, worker_thread, &w1);
    pthread_create(&tids[2], NULL, worker_thread, &w2);
    pthread_create(&tids[3], NULL, worker_thread, &w3);
    for (int i = 0; i < 4; i++) pthread_join(tids[i], NULL);

    printf("\n================ RESULTS (frames=%d, %d references) ================\n",
           frames, nref);
    printf("Reference string: ");
    for (int i = 0; i < nref; i++) printf("%d ", refs[i]);
    printf("\n\n");
    print_summary(&r_fifo);
    print_summary(&r_lru);
    print_summary(&r_opt);
    print_summary(&r_clock);

    if (show_trace) {
        print_trace("FIFO", &r_fifo);
        print_trace("LRU", &r_lru);
        print_trace("OPT", &r_opt);
        print_trace("CLOCK", &r_clock);
    }

    /* which algorithm wins? */
    AlgoResult *best = &r_opt;
    if (r_fifo.faults < best->faults) best = &r_fifo;
    if (r_lru.faults < best->faults) best = &r_lru;
    if (r_clock.faults < best->faults) best = &r_clock;
    printf("\nBest performer on this string: %s (%d page faults)\n",
           best->name, best->faults);
}

int main(void)
{
    pthread_mutex_init(&result_mutex, NULL);

    char cmd[16];
    while (1) {
        printf("\n================================================\n");
        printf("  PAGE REPLACEMENT SIMULATOR - CSE323\n");
        printf("================================================\n");
        printf("  Frames: %d | References: %d\n", frames, nref);
        printf("\n  1. Run on classic textbook string\n");
        printf("  2. Run on random string (type count, max page)\n");
        printf("  3. Enter reference string manually\n");
        printf("  4. Change number of frames\n");
        printf("  5. Toggle frame-by-frame trace (currently %s)\n",
               trace_enabled ? "ON" : "OFF");
        printf("  0. Exit\n");
        printf("  Choose: ");
        if (!fgets(cmd, sizeof cmd, stdin)) break;
        switch (atoi(cmd)) {
        case 1: classic_refs(); run_all(trace_enabled); break;
        case 2: {
            char line[64];
            int count, maxp;
            printf("  count: "); if (!fgets(line, sizeof line, stdin)) break; count = atoi(line);
            printf("  max page number: "); if (!fgets(line, sizeof line, stdin)) break; maxp = atoi(line);
            random_refs(count < MAX_REF ? count : MAX_REF, maxp, (unsigned)time(NULL));
            run_all(trace_enabled);
            break;
        }
        case 3: manual_refs(); run_all(trace_enabled); break;
        case 4:
            printf("  Frames (1-%d): ", MAX_FRAMES);
            if (fgets(cmd, sizeof cmd, stdin)) {
                int f = atoi(cmd);
                if (f >= 1 && f <= MAX_FRAMES) frames = f;
            }
            break;
        case 5: trace_enabled = !trace_enabled; break;
        case 0: return 0;
        }
    }
    return 0;
}

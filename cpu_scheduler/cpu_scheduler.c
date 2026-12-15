/*
 * CPU Scheduling Simulator (terminal UI)
 * Algorithms: FCFS, SJF, SRTF, Priority (NP/P), Round Robin
 *
 * Build:  gcc -O2 -Wall -o cpu_scheduler cpu_scheduler.c
 * Run:    ./cpu_scheduler
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXP   20
#define MAXSEG 5000
#define MAXT   100000
#define LINEW  76

#define RESET  "\033[0m"
#define BOLD   "\033[1m"
#define DIM    "\033[2m"
#define CYAN   "\033[36m"
#define GREEN  "\033[32m"
#define YELLOW "\033[33m"

typedef struct { int pid, at, bt, pr, rem, ct, tat, wt, rt; } Proc;
typedef struct { int pid, start, end; } Seg;   /* pid = -1 means CPU idle */
typedef struct { double wt, tat, rt, util, thr; int cs; } Stats;
typedef enum { FCFS, SJF, SRTF, PRIO_NP, PRIO_P, RR, NALGO } Algo;

static const char *ALGO_NAME[NALGO] = {
    "First Come First Served (FCFS)",
    "Shortest Job First (non-preemptive)",
    "Shortest Remaining Time First (preemptive)",
    "Priority Scheduling (non-preemptive)",
    "Priority Scheduling (preemptive)",
    "Round Robin"
};
static const char *ALGO_SHORT[NALGO] = {
    "FCFS", "SJF", "SRTF", "Prio-NP", "Prio-P", "RR"
};

static Proc procs[MAXP];
static int  nproc = 0;

/* ---------- input helpers ---------- */

static int read_line(char *buf, size_t sz) {
    if (!fgets(buf, (int)sz, stdin)) return 0;
    buf[strcspn(buf, "\r\n")] = 0;
    return 1;
}

static int read_int(const char *prompt, int lo, int hi) {
    char buf[128];
    int v;
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) exit(0);
        if (sscanf(buf, "%d", &v) == 1 && v >= lo && v <= hi) return v;
        printf(YELLOW "  Enter a number between %d and %d.\n" RESET, lo, hi);
    }
}

static void pause_prompt(void) {
    char buf[16];
    printf(DIM "\nPress Enter to continue..." RESET);
    fflush(stdout);
    read_line(buf, sizeof buf);
}

/* ---------- simulation core ---------- */

static void add_seg(Seg *g, int *ng, int pid, int t) {
    if (*ng > 0 && g[*ng - 1].pid == pid && g[*ng - 1].end == t) {
        g[*ng - 1].end++;
    } else if (*ng < MAXSEG) {
        g[*ng].pid = pid; g[*ng].start = t; g[*ng].end = t + 1;
        (*ng)++;
    }
}

/* returns 1 if candidate i is strictly better than current best b */
static int better(Algo a, const Proc *p, int i, int b) {
    switch (a) {
        case FCFS:    return p[i].at  < p[b].at;
        case SJF:     return p[i].bt  < p[b].bt;
        case SRTF:    return p[i].rem < p[b].rem;
        case PRIO_NP:
        case PRIO_P:  return p[i].pr  < p[b].pr;
        default:      return 0;
    }
}

static void simulate(Algo a, int quantum, Proc *p, Seg *g, int *ng, Stats *s) {
    int queue[MAXP + 1], head = 0, tail = 0, cnt = 0;
    int time = 0, done = 0, run = -1, qleft = 0, busy = 0;
    int preemptive = (a == SRTF || a == PRIO_P);
    *ng = 0;

#define PUSH(x) do { queue[tail] = (x); tail = (tail + 1) % (MAXP + 1); cnt++; } while (0)
#define PUSH_ARRIVALS(t) do { if (a == RR) for (int k = 0; k < nproc; k++) if (p[k].at == (t)) PUSH(k); } while (0)

    for (int i = 0; i < nproc; i++) { p[i].rem = p[i].bt; p[i].rt = -1; p[i].ct = 0; }
    PUSH_ARRIVALS(0);

    while (done < nproc && time < MAXT) {
        int pick = -1;

        if (a == RR) {
            if (run == -1 && cnt > 0) {
                run = queue[head]; head = (head + 1) % (MAXP + 1); cnt--;
                qleft = quantum;
            }
            pick = run;
        } else if (run != -1 && !preemptive) {
            pick = run;
        } else {
            int best = run;
            for (int i = 0; i < nproc; i++) {
                if (p[i].at <= time && p[i].rem > 0 && i != best)
                    if (best == -1 || better(a, p, i, best)) best = i;
            }
            pick = best;
        }

        if (pick == -1) {                       /* CPU idle */
            add_seg(g, ng, -1, time);
            time++;
            PUSH_ARRIVALS(time);
            continue;
        }

        run = pick;
        add_seg(g, ng, p[pick].pid, time);
        if (p[pick].rt < 0) p[pick].rt = time - p[pick].at;
        p[pick].rem--;
        time++;
        busy++;
        PUSH_ARRIVALS(time);

        if (p[pick].rem == 0) {
            p[pick].ct = time;
            done++;
            run = -1;
        } else if (a == RR && --qleft == 0) {
            PUSH(run);
            run = -1;
        }
    }
#undef PUSH
#undef PUSH_ARRIVALS

    memset(s, 0, sizeof *s);
    for (int i = 0; i < nproc; i++) {
        p[i].tat = p[i].ct - p[i].at;
        p[i].wt  = p[i].tat - p[i].bt;
        s->wt  += p[i].wt;
        s->tat += p[i].tat;
        s->rt  += p[i].rt;
    }
    s->wt /= nproc; s->tat /= nproc; s->rt /= nproc;
    s->util = time ? 100.0 * busy / time : 0;
    s->thr  = time ? (double)nproc / time : 0;
    int last = -2;
    for (int i = 0; i < *ng; i++) {
        if (g[i].pid == -1) continue;
        if (last != -2 && g[i].pid != last) s->cs++;
        last = g[i].pid;
    }
}

/* ---------- output ---------- */

static const char *pid_color(int pid) {
    static const char *c[] = {"\033[41;97m", "\033[42;30m", "\033[43;30m",
                              "\033[44;97m", "\033[45;97m", "\033[46;30m"};
    return pid < 0 ? "\033[100;97m" : c[pid % 6];
}

static int seg_width(const Seg *s) {
    int w = (s->end - s->start) * 2;
    if (w < 4) w = 4;
    if (w > 14) w = 14;
    return w;
}

static void print_gantt_row(const Seg *g, int from, int to) {
    printf("  +");
    for (int i = from; i < to; i++) { for (int k = 0; k < seg_width(&g[i]); k++) putchar('-'); putchar('+'); }
    printf("\n  |");
    for (int i = from; i < to; i++) {
        int w = seg_width(&g[i]);
        char label[16];
        if (g[i].pid < 0) snprintf(label, sizeof label, "IDLE");
        else              snprintf(label, sizeof label, "P%d", g[i].pid);
        int len = (int)strlen(label), lp = (w - len) / 2, rp = w - len - lp;
        printf("%s%*s%s%*s" RESET "|", pid_color(g[i].pid), lp, "", label, rp, "");
    }
    printf("\n  +");
    for (int i = from; i < to; i++) { for (int k = 0; k < seg_width(&g[i]); k++) putchar('-'); putchar('+'); }
    printf("\n  ");
    for (int i = from; i < to; i++) printf("%-*d", seg_width(&g[i]) + 1, g[i].start);
    printf("%d\n", g[to - 1].end);
}

static void print_gantt(const Seg *g, int ng) {
    printf(BOLD "\n  Gantt Chart\n" RESET);
    int from = 0, used = 0;
    for (int i = 0; i < ng; i++) {
        int w = seg_width(&g[i]) + 1;
        if (used + w > LINEW && i > from) {
            print_gantt_row(g, from, i);
            printf("\n");
            from = i; used = 0;
        }
        used += w;
    }
    if (from < ng) print_gantt_row(g, from, ng);
}

static void print_table(const Proc *p, int showpr) {
    printf(BOLD "\n  %-5s %-8s %-7s", "PID", "Arrival", "Burst");
    if (showpr) printf(" %-8s", "Priority");
    printf(" %-11s %-11s %-8s %-8s\n" RESET, "Completion", "Turnaround", "Waiting", "Response");
    for (int i = 0; i < nproc; i++) {
        printf("  P%-4d %-8d %-7d", p[i].pid, p[i].at, p[i].bt);
        if (showpr) printf(" %-8d", p[i].pr);
        printf(" %-11d %-11d %-8d %-8d\n", p[i].ct, p[i].tat, p[i].wt, p[i].rt);
    }
}

static void print_stats(const Stats *s) {
    printf(BOLD "\n  Summary\n" RESET);
    printf("  Avg waiting time    : " GREEN "%.2f\n" RESET, s->wt);
    printf("  Avg turnaround time : " GREEN "%.2f\n" RESET, s->tat);
    printf("  Avg response time   : " GREEN "%.2f\n" RESET, s->rt);
    printf("  CPU utilization     : " GREEN "%.1f%%\n" RESET, s->util);
    printf("  Throughput          : " GREEN "%.3f processes/unit\n" RESET, s->thr);
    printf("  Context switches    : " GREEN "%d\n" RESET, s->cs);
}

static void clear_screen(void) { printf("\033[2J\033[H"); }

static void banner(void) {
    clear_screen();
    printf(CYAN BOLD
        "  +--------------------------------------------------+\n"
        "  |           CPU SCHEDULING SIMULATOR               |\n"
        "  +--------------------------------------------------+\n" RESET);
    printf(DIM "  Processes loaded: %d\n\n" RESET, nproc);
}

/* ---------- actions ---------- */

static void enter_processes(void) {
    nproc = read_int("  Number of processes (1-20): ", 1, MAXP);
    for (int i = 0; i < nproc; i++) {
        printf(BOLD "\n  Process P%d\n" RESET, i + 1);
        procs[i].pid = i + 1;
        procs[i].at  = read_int("    Arrival time  : ", 0, 10000);
        procs[i].bt  = read_int("    Burst time    : ", 1, 10000);
        procs[i].pr  = read_int("    Priority (lower = higher): ", 0, 1000);
    }
}

static void load_sample(void) {
    static const int d[5][3] = {{0, 8, 3}, {1, 4, 1}, {2, 9, 4}, {3, 5, 2}, {4, 2, 5}};
    nproc = 5;
    for (int i = 0; i < nproc; i++) {
        procs[i].pid = i + 1;
        procs[i].at = d[i][0]; procs[i].bt = d[i][1]; procs[i].pr = d[i][2];
    }
}

static void show_processes(void) {
    printf(BOLD "\n  %-5s %-8s %-7s %-8s\n" RESET, "PID", "Arrival", "Burst", "Priority");
    for (int i = 0; i < nproc; i++)
        printf("  P%-4d %-8d %-7d %-8d\n", procs[i].pid, procs[i].at, procs[i].bt, procs[i].pr);
}

static void run_one(void) {
    printf(BOLD "\n  Choose algorithm\n" RESET);
    for (int i = 0; i < NALGO; i++) printf("   %d. %s\n", i + 1, ALGO_NAME[i]);
    Algo a = (Algo)(read_int("  > ", 1, NALGO) - 1);
    int q = 0;
    if (a == RR) q = read_int("  Time quantum: ", 1, 1000);

    Proc work[MAXP]; Seg gantt[MAXSEG]; int ng; Stats st;
    memcpy(work, procs, sizeof procs);
    simulate(a, q, work, gantt, &ng, &st);

    banner();
    printf(BOLD YELLOW "  %s" RESET, ALGO_NAME[a]);
    if (a == RR) printf(" (quantum = %d)", q);
    printf("\n");
    print_gantt(gantt, ng);
    print_table(work, a == PRIO_NP || a == PRIO_P);
    print_stats(&st);
}

static void compare_all(void) {
    int q = read_int("  Time quantum for Round Robin: ", 1, 1000);
    banner();
    printf(BOLD "  Algorithm comparison" RESET " (RR quantum = %d)\n\n", q);
    printf(BOLD "  %-9s %-9s %-11s %-10s %-8s %-6s\n" RESET,
           "Algo", "Avg WT", "Avg TAT", "Avg RT", "CPU %", "CS");

    double bestwt = 1e18; int bestidx = 0; Stats all[NALGO];
    for (int a = 0; a < NALGO; a++) {
        Proc work[MAXP]; Seg gantt[MAXSEG]; int ng;
        memcpy(work, procs, sizeof procs);
        simulate((Algo)a, q, work, gantt, &ng, &all[a]);
        if (all[a].wt < bestwt) { bestwt = all[a].wt; bestidx = a; }
    }
    for (int a = 0; a < NALGO; a++) {
        printf("  %-9s %-9.2f %-11.2f %-10.2f %-8.1f %-6d%s\n", ALGO_SHORT[a],
               all[a].wt, all[a].tat, all[a].rt, all[a].util, all[a].cs,
               a == bestidx ? GREEN "  <- lowest avg waiting time" RESET : "");
    }
}

int main(void) {
    load_sample();
    for (;;) {
        banner();
        printf("   1. Enter processes manually\n"
               "   2. Load sample data\n"
               "   3. View processes\n"
               "   4. Run a scheduling algorithm\n"
               "   5. Compare all algorithms\n"
               "   0. Exit\n\n");
        int c = read_int("  > ", 0, 5);
        if (c == 0) { printf("\n  Goodbye!\n"); return 0; }
        if (c == 1) enter_processes();
        else if (c == 2) { load_sample(); printf(GREEN "  Sample data loaded.\n" RESET); }
        else if (c == 3) show_processes();
        else if (c == 4) run_one();
        else if (c == 5) compare_all();
        if (c != 1) pause_prompt();
    }
}

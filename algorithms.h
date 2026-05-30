#pragma once
#include <climits>

const int MAX_P     = 10;
const int MAX_GANTT = 500;
const int MAX_FRM   = 7;
const int MAX_PGS   = 30;
const int MAX_STEPS = 30;

struct Process {
    int pid, arrival, burst, priority;
    int wt, tat, start_time, finish_time;
    bool done;
    int remaining;
};

struct GanttBlock {
    int pid;   // -1 = idle
    int start, end;
};

struct MemStep {
    int  frames[MAX_FRM];
    bool fault;
    int  page;
};

// Sort by arrival time (bubble sort)
static void sortByArrival(Process p[], int n) {
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (p[j].arrival > p[j+1].arrival) {
                Process t = p[j]; p[j] = p[j+1]; p[j+1] = t;
            }
}

// FCFS: sort by arrival, run each in order
inline void run_fcfs(Process p[], int n, GanttBlock g[], int& gn) {
    sortByArrival(p, n);
    int t = 0; gn = 0;
    for (int i = 0; i < n; i++) {
        if (t < p[i].arrival) {
            g[gn++] = {-1, t, p[i].arrival};
            t = p[i].arrival;
        }
        p[i].start_time  = t;
        p[i].wt          = t - p[i].arrival;
        t               += p[i].burst;
        p[i].finish_time = t;
        p[i].tat         = t - p[i].arrival;
        g[gn++] = {p[i].pid, p[i].start_time, p[i].finish_time};
    }
}

// SJF Non-Preemptive: pick shortest burst among arrived processes
inline void run_sjf(Process p[], int n, GanttBlock g[], int& gn) {
    bool done[MAX_P] = {};
    int t = 0, comp = 0; gn = 0;
    while (comp < n) {
        int idx = -1;
        for (int i = 0; i < n; i++)
            if (!done[i] && p[i].arrival <= t)
                if (idx == -1 || p[i].burst < p[idx].burst)
                    idx = i;
        if (idx == -1) {
            int nxt = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i] && p[i].arrival < nxt) nxt = p[i].arrival;
            if (nxt == INT_MAX) break;
            g[gn++] = {-1, t, nxt}; t = nxt;
        } else {
            p[idx].start_time  = t;
            p[idx].wt          = t - p[idx].arrival;
            t                 += p[idx].burst;
            p[idx].finish_time = t;
            p[idx].tat         = t - p[idx].arrival;
            g[gn++] = {p[idx].pid, p[idx].start_time, p[idx].finish_time};
            done[idx] = true; comp++;
        }
    }
}

// Round Robin: each process gets 'q' time units then cycles
inline void run_rr(Process p[], int n, int q, GanttBlock g[], int& gn) {
    sortByArrival(p, n);
    int rem[MAX_P], Q[MAX_P * 300];
    bool inQ[MAX_P] = {}, done[MAX_P] = {}, started[MAX_P] = {};
    for (int i = 0; i < n; i++) rem[i] = p[i].burst;
    int qf = 0, qb = 0, t = 0, comp = 0; gn = 0;

    for (int i = 0; i < n; i++)
        if (p[i].arrival <= 0) { Q[qb++] = i; inQ[i] = true; }
    if (qb == 0) { t = p[0].arrival; Q[qb++] = 0; inQ[0] = true; }

    while (comp < n) {
        if (qf == qb) {
            int nxt = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i] && !inQ[i] && p[i].arrival < nxt) nxt = p[i].arrival;
            if (nxt == INT_MAX) break;
            g[gn++] = {-1, t, nxt}; t = nxt;
            for (int i = 0; i < n; i++)
                if (!done[i] && !inQ[i] && p[i].arrival <= t) { Q[qb++] = i; inQ[i] = true; }
            continue;
        }
        int idx = Q[qf++]; inQ[idx] = false;
        if (done[idx]) continue;
        if (!started[idx]) { p[idx].start_time = t; started[idx] = true; }

        int exec = (rem[idx] < q) ? rem[idx] : q;
        g[gn++] = {p[idx].pid, t, t + exec};
        t += exec; rem[idx] -= exec;

        for (int i = 0; i < n; i++)
            if (!done[i] && !inQ[i] && i != idx && p[i].arrival <= t && rem[i] > 0)
                { Q[qb++] = i; inQ[i] = true; }

        if (rem[idx] > 0) { Q[qb++] = idx; inQ[idx] = true; }
        else {
            p[idx].finish_time = t;
            p[idx].tat         = t - p[idx].arrival;
            p[idx].wt          = p[idx].tat - p[idx].burst;
            if (p[idx].wt < 0) p[idx].wt = 0;
            done[idx] = true; comp++;
        }
    }
}

// FIFO Page Replacement: replace the oldest page in memory
inline void run_fifo(int pages[], int pn, int fc,
                     MemStep steps[], int& sn, int& faults) {
    int fr[MAX_FRM];
    for (int i = 0; i < fc; i++) fr[i] = -1;
    int nxt = 0; faults = 0; sn = 0;
    for (int i = 0; i < pn && sn < MAX_STEPS; i++) {
        int pg = pages[i]; bool hit = false;
        for (int j = 0; j < fc; j++) if (fr[j] == pg) { hit = true; break; }
        steps[sn].page = pg; steps[sn].fault = !hit;
        if (!hit) { fr[nxt] = pg; nxt = (nxt + 1) % fc; faults++; }
        for (int j = 0; j < fc; j++) steps[sn].frames[j] = fr[j];
        sn++;
    }
}

// LRU Page Replacement: replace least recently used page
inline void run_lru(int pages[], int pn, int fc,
                    MemStep steps[], int& sn, int& faults) {
    int fr[MAX_FRM], used[MAX_FRM];
    for (int i = 0; i < fc; i++) { fr[i] = -1; used[i] = -1; }
    faults = 0; sn = 0;
    for (int i = 0; i < pn && sn < MAX_STEPS; i++) {
        int pg = pages[i]; bool hit = false; int hj = -1;
        for (int j = 0; j < fc; j++) if (fr[j] == pg) { hit = true; hj = j; break; }
        steps[sn].page = pg; steps[sn].fault = !hit;
        if (!hit) {
            int lj = 0;
            for (int j = 1; j < fc; j++) if (used[j] < used[lj]) lj = j;
            fr[lj] = pg; used[lj] = i; faults++;
        } else used[hj] = i;
        for (int j = 0; j < fc; j++) steps[sn].frames[j] = fr[j];
        sn++;
    }
}







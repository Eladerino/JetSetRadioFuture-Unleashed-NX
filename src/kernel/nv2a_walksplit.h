/* RECOMP_WALKSPLIT: where the executor's walk time goes, every
 * microsecond of it.
 *
 * The [perf] "ms in the walk" figure is one clock pair around the
 * executor's walk block (xbox_memory_layout.c). The segment timers so
 * far bracketed pieces of it and left about a third unexplained. This
 * charges the walk's time exclusively: there is one running clock, and
 * each boundary (a bracket opening or closing) charges the time since
 * the previous boundary to whichever bracket is innermost. The buckets
 * therefore add up to the walk exactly, by construction: nothing can
 * fall between them, and what no inner bracket claims shows up as the
 * walk's own remainder instead of vanishing.
 *
 *   RECOMP_WALKSPLIT=1  coarse: decode loop (with dispatch in it), eager
 *                       poll, ring copy, the queue's waits by reason,
 *                       log lines. A handful of boundaries a frame.
 *   RECOMP_WALKSPLIT=2  adds per command: fence check, method runs, index
 *                       runs, single methods, so "decode" becomes the
 *                       decode loop's own cost. Tens of thousands of
 *                       boundaries a frame; the report prints what they
 *                       cost so the arm can be read net of the probe.
 *
 * Only the executor thread charges anything: the brackets are live only
 * between nv2a_ws_walk_begin and nv2a_ws_walk_end on that thread (the
 * depth is thread-local), so a queue wait on any other thread is not
 * counted. Absent or 0, every bracket is one load and a branch. */
#ifndef NV2A_WALKSPLIT_H
#define NV2A_WALKSPLIT_H

#include <stdint.h>
#include <time.h>

enum {
    WS_WALK,        /* the walk block's own remainder */
    WS_DECODE,      /* nv2a_pb_scan's loop (level 1: with dispatch in it) */
    WS_POLL,        /* the eager GET poll every 1024 words */
    WS_SNAP,        /* covering the span in the copy (snap_ensure) */
    WS_FENCE,       /* level 2: the fence check before a bulk run */
    WS_RUN,         /* level 2: nv2a_pb_exec_run, one command's run */
    WS_IDX,         /* level 2: nv2a_pb_exec_indices, one index run */
    WS_METHOD,      /* level 2: the word-by-word path, one command */
    WS_WAIT_ROOM,   /* the queue's prod_wait, by reason (order = W_*) */
    WS_WAIT_FLIPS,
    WS_WAIT_SYNC,
    WS_WAIT_ALL,
    WS_REPORT,      /* the walk's own log lines */
    WS_N
};

#define WS_DEPTH 8

extern int g_ws_level;                  /* -1 unread, 0 off, 1, 2 */
extern __thread int g_ws_sp;            /* bracket depth; 0 outside the walk */
extern __thread int g_ws_stack[WS_DEPTH];
extern __thread uint64_t g_ws_last;
extern volatile uint64_t g_ws_acc[WS_N];   /* ticks, executor thread only */
extern volatile uint64_t g_ws_bounds;

void nv2a_ws_walk_begin(void);
void nv2a_ws_walk_end(void);

static inline uint64_t ws_tick(void)
{
#if defined(__SWITCH__) && defined(__aarch64__)
    /* The physical counter, exactly as libnx's armGetSystemTick reads
     * it (19.2 MHz). Not cntvct_el0: Horizon does not open the virtual
     * counter to EL0, so reading it traps and the process dies at the
     * first walk (hardware, 2026-11-24: both level-1 boots crashed at
     * the first KickOff). */
    uint64_t t;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t));
    return t;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
#endif
}

static inline void ws_charge(uint64_t now)
{
    int top = g_ws_sp - 1;
    if (top >= WS_DEPTH) top = WS_DEPTH - 1;
    if (top < 0) return;                /* step (b): never index with top == -1 */
    g_ws_acc[g_ws_stack[top]] += now - g_ws_last;
    g_ws_last = now;
    g_ws_bounds++;
}

static inline void ws_push(int level, int phase)
{
    if (__builtin_expect(g_ws_level >= level && g_ws_sp > 0, 0)) {
        ws_charge(ws_tick());
        if (g_ws_sp < WS_DEPTH) g_ws_stack[g_ws_sp] = phase;
        g_ws_sp++;
    }
}

static inline void ws_pop(int level)
{
    if (__builtin_expect(g_ws_level >= level && g_ws_sp > 1, 0)) {
        ws_charge(ws_tick());
        g_ws_sp--;
    }
}

#endif

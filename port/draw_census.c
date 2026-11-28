/* The draw census: where each frame's draws come from, and how long D3D
 * waits on the GPU. A test build's instrument, after spriteice/JSRF-PC
 * 3f5a309 ("draws by where they come from, D3D's long waits"), adapted to
 * this fork: no Far buildings here, so every map area drawn is the game's
 * own, and the question becomes how many of those are in view.
 *
 * Built only with JSRF_DRAW_CENSUS=ON (tools/switch/build.sh:
 * JSRF_DRAW_CENSUS=1). Other builds don't compile this file, and the
 * functions it wraps keep their generated bodies under their own names, so
 * a release build is the same code as before. In a census build it logs
 * only with JSRF_DRAW_LOG=1 (options.txt, with log=1); off, each wrapper is
 * a test and a call.
 *
 * Every 5 seconds:
 *
 *   [DRAW] t=60.0 draws a frame: map areas in view 412.0 (17.0 areas), out
 *   of view 20.0 (1.0 areas), map passes outside a piece 3.0, shadow
 *   passes 80.0, rest 300.0; 815.0 in all; pieces seen 95.0
 *   [DRAW] t=60.0 D3D fence waits a frame: 2.0 slept to NOP(5) (1.2 ms,
 *   longest 3.1 ms, 40 KB behind on average, its fence written 0.4 ms
 *   before the wait ended, 0 not seen), 6.0 spun (0.8 ms), 30.0 passed at once
 *
 * Where the draws come from. The map's four passes draw an area's pieces
 * one at a time, each between the matrix push sub_001BA9C0 and the pop
 * sub_001BAA50, with the area's number in ebx: sub_0006B6A0 (pass 0, which
 * counts the areas), sub_0006B8F0 (pass 1), sub_0006C360 (pass 7) and
 * sub_0006BA80 (the shadow passes, 17 and 18). Each pass is wrapped, so
 * its draws are the map's; inside one, a push from a piece's call site
 * names the piece's area, and the area is in view when the box round the
 * six points of its volume passes the game's own sphere test against the
 * view, through the matrix on top of the game's stack. D3D's six calls
 * that start a draw are wrapped and count each draw under what is current.
 * The rest is everything outside the passes: characters, objects, the
 * HUD. A map pass's draws outside any piece (pass 0's backdrop) are the
 * "outside a piece" figure.
 *
 * The rest, by who drew it (one line each, the busiest 16 callers):
 *
 *   [DRAWREST] t=60.0 #1 120.0 a frame (15.8% of the rest) 0x0004A1B3 < 0x0004C210 < 0x00013F02
 *   [DRAWREST] t=60.0 top 4 61.2%, top 16 88.0%, 41 callers, 760.0 a frame in all
 *
 * Each draw in the rest is keyed by three return addresses: the one D3D's
 * draw call returns to, then the next two found on the guest stack (a
 * dword inside the XBE image whose bytes before it are an x86 call). The
 * scan is a heuristic: a stale return address left on the stack can stand
 * in for a real caller, so read the first address as exact and the other
 * two as very likely. The addresses name game functions through the
 * generated code (sub_XXXXXXXX holds them) or tools/switch/prof.sh.
 *
 * "pieces seen" says whether the push wrap is reached at all: the regen
 * chain's leaf inliner (tools/regen/jsrf_inline_leaves.py) can copy a small
 * function into its callers, and an inlined call never comes here. 0 with
 * map draws counted means the in/out split is missing, and all of the map
 * shows as "outside a piece".
 *
 * D3D's waits. sub_00191440 waits for the fence word to reach a number.
 * Short of it, it asks sub_001910E0 how far the GPU still has to read
 * (recomp_manual.c, which may clamp the answer on the Switch): under 32 KB
 * it spins on the word, from there it sleeps until the walk raises NOP(5).
 * Each call is timed; the last answer during it says which way it waited,
 * none means the fence had already passed. For the sleeps, the walk's last
 * 64 fence writes (nv2a_pb_exec_dk.c's g_pb_fence_hook) say how long before
 * the wait ended the number it waited for had been written: time spent
 * waiting for NOP(5) rather than for the GPU. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "recomp/gen/recomp_types.h"
extern ptrdiff_t g_xbox_mem_offset;

/* ---- the game's addresses (US XBE) -------------------------------------- */
#define PIECE_PASS0_IN   0x0006B839u   /* sub_0006B6A0's push, a piece */
#define PIECE_PASS0_OUT  0x0006B892u   /* and its pop */
#define PIECE_PASS1_IN   0x0006B9C6u   /* sub_0006B8F0 */
#define PIECE_PASS1_OUT  0x0006BA1Fu
#define PIECE_PASS7_IN   0x0006C401u   /* sub_0006C360 */
#define PIECE_PASS7_OUT  0x0006C4D9u
#define MATRIX_STACK     0x00264C04u   /* -> the game's matrix stack: +0 its top */
#define VIEW_NEAR        0x0022E6ACu   /* the near and far distances of its sphere test */
#define VIEW_FAR         0x0022E6B0u
#define VIEW_PLANES      0x00264E78u   /* its 8 floats of side and vertical planes */
#define AREA_SET         0x0020C6C0u   /* the set's maker: +4 the map */
#define MAP_AREAS        0x04u         /* the map: its areas, and how many */
#define MAP_COUNT        0x08u
#define AREA_SIZE        0x154u        /* an area: its volume first, 6 points then 6 normals */
#define D3D_DEVICE       0x0019DCE0u   /* -> D3D's device */
#define D3D_NEWEST       0x030u        /* the newest fence number handed out */
#define D3D_FENCE_WORD   0x034u        /* the address of the word the fences write */
#define D3D_HOW_FAR_RET  0x00191489u   /* sub_00191440's call of sub_001910E0 */
#define D3D_WAIT_FAR     0x8000u       /* from this far on, D3D sleeps on NOP(5) */

#define GUEST_LO 0x10000u
#define GUEST_HI (64u << 20)
static int g_ok(uint32_t a, uint32_t n) { return a >= GUEST_LO && a < GUEST_HI - n; }
static uint32_t u32(uint32_t a) { return *(volatile uint32_t *)((uint8_t *)g_xbox_mem_offset + a); }
static const float *fp(uint32_t a) { return (const float *)((uint8_t *)g_xbox_mem_offset + a); }

static long long now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/* ---- on or off ----------------------------------------------------------- */
extern void (*volatile g_pb_fence_hook)(uint32_t value);
extern void (*volatile g_d3d_told_hook)(uint32_t from, uint32_t real, uint32_t told);
static void fence_written(uint32_t value);
static void d3d_told(uint32_t from, uint32_t real, uint32_t told);

static int s_on = -1;
static long long s_t0_us;
static int census_init(void)
{
    s_t0_us = now_us();
    const char *e = getenv("JSRF_DRAW_LOG");
    s_on = (e && e[0] == '1') ? 1 : 0;
    if (s_on) {
        g_pb_fence_hook = fence_written;
        g_d3d_told_hook = d3d_told;
    }
    fprintf(stderr, "[DRAW] census build: %s\n",
            s_on ? "logging every 5 s (JSRF_DRAW_LOG=1)" : "off (JSRF_DRAW_LOG=1 turns it on)");
    return s_on;
}
static inline int census_on(void) { return s_on < 0 ? census_init() : s_on; }

/* ---- the game's view test ------------------------------------------------ */

/* Whether the box round the six points of an area's volume is in the view:
 * the game's test of the sphere round it, after the matrix m (row vectors,
 * as the game's stack keeps them: m[12..14] the move). view: near, far, then
 * the 8 floats at VIEW_PLANES (for y >= 0, x <= 0, x > 0 and y < 0, a radius
 * factor and a slope). As 3f5a309's draw_area_in_view. */
static int area_in_view(const float *volume, const float m[16], const float view[10])
{
    float lo[3], hi[3], c[3], r, x, y, z, d2 = 0.0f;
    int i, k;
    for (k = 0; k < 3; k++) lo[k] = hi[k] = volume[k];
    for (i = 1; i < 6; i++)
        for (k = 0; k < 3; k++) {
            float v = volume[i * 3 + k];
            if (v < lo[k]) lo[k] = v;
            if (v > hi[k]) hi[k] = v;
        }
    for (k = 0; k < 3; k++) {
        c[k] = 0.5f * (lo[k] + hi[k]);
        d2 += 0.25f * (hi[k] - lo[k]) * (hi[k] - lo[k]);
    }
    r = sqrtf(d2);
    x = c[0] * m[0] + c[1] * m[4] + c[2] * m[8] + m[12];
    y = c[0] * m[1] + c[1] * m[5] + c[2] * m[9] + m[13];
    z = c[0] * m[2] + c[1] * m[6] + c[2] * m[10] + m[14];
    if (!(z + r > view[0]) || !(z - r < view[1])) return 0;
    if (x <= 0.0f ? !(x + r * view[4] > z * view[5]) : !(x - r * view[6] < z * view[7])) return 0;
    if (y >= 0.0f ? !(y - r * view[2] < z * view[3]) : !(y + r * view[8] > z * view[9])) return 0;
    return 1;
}

/* ---- where the draws come from ------------------------------------------ */
enum { FROM_IN, FROM_OUT, FROM_LOOSE, FROM_SHADOWS, FROM_REST, FROMS };

/* All of this is the game thread's: the passes and D3D's draw calls run
 * there, and so does the frame's draw that prints. */
static int s_from = FROM_REST;          /* what a draw now counts under */
static int s_pass = -1;                 /* the map pass running, -1 none */
static int s_piece_pass = -1, s_piece_area = -1, s_piece_from = FROM_IN;
static unsigned long s_draws[FROMS], s_areas[2], s_pieces, s_frames;
static long long s_since_us = -1;

/* A piece of pass `pass` starts, for `area`: in view or not, asked on the
 * area's first piece in the pass (the push is about to copy the matrix on
 * top of the stack for it). No map or no matrix: in view. */
static void piece_start(int pass, uint32_t area)
{
    s_pieces++;
    if (pass != s_piece_pass || (int)area != s_piece_area) {
        uint32_t stack = u32(MATRIX_STACK), map = u32(AREA_SET + MAP_AREAS), table, n;
        int in = 1, k;
        s_piece_pass = pass;
        s_piece_area = (int)area;
        if (g_ok(stack, 4) && g_ok(u32(stack), 64) && g_ok(map, MAP_COUNT + 4)) {
            table = u32(map + MAP_AREAS);
            n = u32(map + MAP_COUNT);
            if (area < n && n <= 4096 && g_ok(table, n * AREA_SIZE)) {
                float view[10];
                view[0] = *fp(VIEW_NEAR);
                view[1] = *fp(VIEW_FAR);
                for (k = 0; k < 8; k++) view[2 + k] = *fp(VIEW_PLANES + 4u * (uint32_t)k);
                in = area_in_view(fp(table + area * AREA_SIZE), fp(u32(stack)), view);
            }
        }
        s_piece_from = in ? FROM_IN : FROM_OUT;
        if (pass == 0) s_areas[in ? 0 : 1]++;
    }
    s_from = s_piece_from;
}

/* A map pass, wrapped: its draws are the map's, outside a piece until the
 * first push says which area. */
#define MAP_PASS(fn, pass, from)                                 \
    extern void fn##_gen(void);                                  \
    void fn(void)                                                \
    {                                                            \
        int sv_from, sv_pass;                                    \
        if (!census_on()) { fn##_gen(); return; }                \
        sv_from = s_from; sv_pass = s_pass;                      \
        s_from = (from); s_pass = (pass); s_piece_pass = -1;     \
        fn##_gen();                                              \
        s_from = sv_from; s_pass = sv_pass;                      \
    }
/* (The extern lines the build scans for, so it renames the generated
 * bodies: port/CMakeLists.txt reads them here, one a line.) */
extern void sub_0006B6A0_gen(void);
extern void sub_0006B8F0_gen(void);
extern void sub_0006C360_gen(void);
extern void sub_0006BA80_gen(void);
MAP_PASS(sub_0006B6A0, 0, FROM_LOOSE)
MAP_PASS(sub_0006B8F0, 1, FROM_LOOSE)
MAP_PASS(sub_0006C360, 7, FROM_LOOSE)
MAP_PASS(sub_0006BA80, 17, FROM_SHADOWS)

/* sub_001BA9C0, the game's matrix push: from a piece's call site in a map
 * pass, the piece starts (ebx its area). From anywhere else, nothing. */
extern void sub_001BA9C0_gen(void);
void sub_001BA9C0(void)
{
    if (s_on > 0 && s_pass >= 0) {
        switch (u32(g_esp)) {
        case PIECE_PASS0_IN: piece_start(0, g_ebx); break;
        case PIECE_PASS1_IN: piece_start(1, g_ebx); break;
        case PIECE_PASS7_IN: piece_start(7, g_ebx); break;
        default: break;
        }
    }
    sub_001BA9C0_gen();
}

/* sub_001BAA50, the pop: after a piece's, its draws are done. */
extern void sub_001BAA50_gen(void);
void sub_001BAA50(void)
{
    if (s_on > 0 && s_pass >= 0) {
        uint32_t ra = u32(g_esp);
        if (ra == PIECE_PASS0_OUT || ra == PIECE_PASS1_OUT || ra == PIECE_PASS7_OUT)
            s_from = FROM_LOOSE;
    }
    sub_001BAA50_gen();
}

/* ---- the rest, by who drew it ------------------------------------------ */
extern uint32_t g_xbox_image_lo, g_xbox_image_hi;

/* Whether a is a return address: inside the image, after an x86 call
 * (E8 rel32; FF /2 as reg, [reg], [reg+d8], [reg+d32] or [d32]). */
static int is_ret(uint32_t a)
{
    const uint8_t *b;
    if (a < g_xbox_image_lo + 8 || a >= g_xbox_image_hi || !g_ok(a - 8, 8)) return 0;
    b = (const uint8_t *)g_xbox_mem_offset + a;
    if (b[-5] == 0xE8) return 1;
    if (b[-2] == 0xFF && (b[-1] & 0x38) == 0x10 && (b[-1] & 0xC0) == 0xC0) return 1;   /* call reg */
    if (b[-2] == 0xFF && (b[-1] & 0x38) == 0x10 && (b[-1] & 0xC0) == 0x00
        && (b[-1] & 7) != 4 && (b[-1] & 7) != 5) return 1;                             /* call [reg] */
    if (b[-3] == 0xFF && (b[-2] & 0x38) == 0x10 && (b[-2] & 0xC0) == 0x40
        && (b[-2] & 7) != 4) return 1;                                                 /* call [reg+d8] */
    if (b[-6] == 0xFF && (b[-5] & 0x38) == 0x10
        && ((b[-5] & 0xC0) == 0x80 || (b[-5] & 0xC7) == 0x05)) return 1;              /* [reg+d32], [d32] */
    return 0;
}

#define REST_SLOTS 1024                 /* a power of two */
#define REST_SCAN  64                   /* dwords of guest stack looked at */
#define REST_TOP   16
static struct { uint32_t ra[3]; unsigned long n; } s_rest[REST_SLOTS];
static unsigned s_rest_used;
static unsigned long s_rest_full;       /* draws with no slot left */

/* A draw in the rest, at the entry of one of D3D's draw calls. */
static void rest_drawn(void)
{
    uint32_t ra[3] = { u32(g_esp), 0, 0 }, h;
    int k = 1, i;
    for (i = 1; i <= REST_SCAN && k < 3; i++) {
        uint32_t v = u32(g_esp + 4u * (uint32_t)i);
        if (v != ra[k - 1] && is_ret(v)) ra[k++] = v;
    }
    h = (ra[0] * 0x9E3779B1u) ^ (ra[1] * 0x85EBCA77u) ^ (ra[2] * 0xC2B2AE3Du);
    for (i = 0; i < REST_SLOTS; i++) {
        unsigned j = (h + (uint32_t)i) & (REST_SLOTS - 1);
        if (!s_rest[j].n) {
            if (s_rest_used >= REST_SLOTS * 3 / 4) break;
            s_rest[j].ra[0] = ra[0]; s_rest[j].ra[1] = ra[1]; s_rest[j].ra[2] = ra[2];
            s_rest[j].n = 1;
            s_rest_used++;
            return;
        }
        if (s_rest[j].ra[0] == ra[0] && s_rest[j].ra[1] == ra[1] && s_rest[j].ra[2] == ra[2]) {
            s_rest[j].n++;
            return;
        }
    }
    s_rest_full++;
}

/* The busiest callers, then how much of the rest the top 4 and 16 hold. */
static void rest_report(double t, double f)
{
    int top[REST_TOP], ntop = 0, i, k;
    unsigned long all = s_rest_full, top4 = 0, topn = 0;
    for (i = 0; i < REST_SLOTS; i++) all += s_rest[i].n;
    /* Picked one at a time, the busiest left each time: every 5 s, cheap. */
    for (k = 0; k < REST_TOP; k++) {
        int best = -1, j;
        for (i = 0; i < REST_SLOTS; i++) {
            if (!s_rest[i].n) continue;
            for (j = 0; j < k && top[j] != i; j++) ;
            if (j < k) continue;
            if (best < 0 || s_rest[i].n > s_rest[best].n) best = i;
        }
        if (best < 0) break;
        top[ntop++] = best;
    }
    for (k = 0; k < ntop; k++) {
        const uint32_t *ra = s_rest[top[k]].ra;
        unsigned long n = s_rest[top[k]].n;
        if (k < 4) top4 += n;
        topn += n;
        fprintf(stderr, "[DRAWREST] t=%.1f #%d %.1f a frame (%.1f%% of the rest) 0x%08X < 0x%08X < 0x%08X\n",
                t, k + 1, n / f, all ? 100.0 * n / all : 0.0, ra[0], ra[1], ra[2]);
    }
    fprintf(stderr, "[DRAWREST] t=%.1f top 4 %.1f%%, top %d %.1f%%, %u callers%s, %.1f a frame in all\n",
            t, all ? 100.0 * top4 / all : 0.0, ntop, all ? 100.0 * topn / all : 0.0, s_rest_used,
            s_rest_full ? " (table full: some not kept)" : "", all / f);
    memset(s_rest, 0, sizeof s_rest);
    s_rest_used = 0;
    s_rest_full = 0;
}

/* D3D's six calls that start a draw (each writes NV2A's BEGIN_END once). */
#define DRAW_CALL(fn)                                            \
    extern void fn##_gen(void);                                  \
    void fn(void)                                                \
    {                                                            \
        if (s_on > 0) {                                          \
            s_draws[s_from]++;                                   \
            if (s_from == FROM_REST) rest_drawn();               \
        }                                                        \
        fn##_gen();                                              \
    }
extern void sub_00198A10_gen(void);
extern void sub_00199060_gen(void);
extern void sub_001991C0_gen(void);
extern void sub_00199300_gen(void);
extern void sub_001993A0_gen(void);
extern void sub_001996A0_gen(void);
DRAW_CALL(sub_00198A10)
DRAW_CALL(sub_00199060)
DRAW_CALL(sub_001991C0)
DRAW_CALL(sub_00199300)
DRAW_CALL(sub_001993A0)
DRAW_CALL(sub_001996A0)

/* ---- D3D's waits --------------------------------------------------------- */

/* The walk's last fence writes, the walk's to write (any thread), read
 * without a lock: one overwritten while read puts that wait's figure a fence
 * late at worst. */
#define FENCE_TIMES 64
static struct { uint32_t value; long long us; } s_fence_times[FENCE_TIMES];
static unsigned s_fence_next;

static void fence_written(uint32_t value)
{
    unsigned i = s_fence_next;
    s_fence_times[i % FENCE_TIMES].value = value;
    s_fence_times[i % FENCE_TIMES].us = now_us();
    __atomic_store_n(&s_fence_next, i + 1, __ATOMIC_RELEASE);
}

/* The wait running (the game thread's), and what sub_001910E0 answered. */
static int s_in_wait, s_looks;
static uint32_t s_told, s_real;

static void d3d_told(uint32_t from, uint32_t real, uint32_t told)
{
    if (!s_in_wait) return;
    s_looks++;
    s_told = told;
    if (from == D3D_HOW_FAR_RET) s_real = real;
}

static struct {
    unsigned long slept, spun, passed, unseen;
    unsigned long long slept_us, spun_us, longest_us, bytes, early_us;
} s_w;

extern void sub_00191440_gen(void);
void sub_00191440(void)
{
    uint32_t time, dev, top;
    long long t0, t1;
    if (!census_on()) { sub_00191440_gen(); return; }
    time = u32(g_esp + 4);
    s_in_wait = 1; s_looks = 0; s_told = 0; s_real = 0;
    t0 = now_us();
    sub_00191440_gen();
    t1 = now_us();
    s_in_wait = 0;
    if (!s_looks) { s_w.passed++; return; }
    if (s_told < D3D_WAIT_FAR) {
        s_w.spun++;
        s_w.spun_us += (unsigned long long)(t1 - t0);
        return;
    }
    s_w.slept++;
    s_w.slept_us += (unsigned long long)(t1 - t0);
    if ((unsigned long long)(t1 - t0) > s_w.longest_us) s_w.longest_us = (unsigned long long)(t1 - t0);
    s_w.bytes += s_real;
    dev = u32(D3D_DEVICE);
    top = g_ok(dev, D3D_NEWEST + 4) ? u32(dev + D3D_NEWEST) : time;
    {   /* When the number it waited for was written, by the walk's ring. */
        unsigned end = __atomic_load_n(&s_fence_next, __ATOMIC_ACQUIRE), i;
        long long reached = -1;
        for (i = end > FENCE_TIMES ? end - FENCE_TIMES : 0; i < end; i++) {
            uint32_t v = s_fence_times[i % FENCE_TIMES].value;
            long long us = s_fence_times[i % FENCE_TIMES].us;
            if (us >= t0 && us <= t1 && top - v <= top - time) { reached = us; break; }
        }
        if (reached < 0) s_w.unseen++;
        else s_w.early_us += (unsigned long long)(t1 - reached);
    }
}

/* ---- the frame ----------------------------------------------------------- */

/* sub_00012C80, the frame's draw: one frame, and the lines every 5 s. */
extern void sub_00012C80_gen(void);
void sub_00012C80(void)
{
    long long now;
    double f, t;
    unsigned long all;
    int k;
    sub_00012C80_gen();
    if (!census_on()) return;
    s_frames++;
    now = now_us();
    if (s_since_us < 0) s_since_us = now;
    if (now - s_since_us < 5000000) return;
    f = s_frames ? (double)s_frames : 1.0;
    t = (now - s_t0_us) / 1e6;
    for (all = 0, k = 0; k < FROMS; k++) all += s_draws[k];
    fprintf(stderr, "[DRAW] t=%.1f draws a frame: map areas in view %.1f (%.1f areas), out of view "
                    "%.1f (%.1f areas), map passes outside a piece %.1f, shadow passes %.1f, "
                    "rest %.1f; %.1f in all; pieces seen %.1f\n",
            t, s_draws[FROM_IN] / f, s_areas[0] / f, s_draws[FROM_OUT] / f, s_areas[1] / f,
            s_draws[FROM_LOOSE] / f, s_draws[FROM_SHADOWS] / f, s_draws[FROM_REST] / f,
            all / f, s_pieces / f);
    fprintf(stderr, "[DRAW] t=%.1f D3D fence waits a frame: %.1f slept to NOP(5) (%.2f ms, longest "
                    "%.1f ms, %.0f KB behind on average, its fence written %.2f ms before the wait "
                    "ended, %lu not seen), %.1f spun (%.2f ms), %.1f passed at once\n",
            t, s_w.slept / f, s_w.slept_us / 1000.0 / f, s_w.longest_us / 1000.0,
            s_w.slept ? s_w.bytes / 1024.0 / s_w.slept : 0.0,
            s_w.slept > s_w.unseen ? s_w.early_us / 1000.0 / (double)(s_w.slept - s_w.unseen) : 0.0,
            s_w.unseen, s_w.spun / f, s_w.spun_us / 1000.0 / f, s_w.passed / f);
    rest_report(t, f);
    memset(s_draws, 0, sizeof s_draws);
    memset(&s_w, 0, sizeof s_w);
    s_areas[0] = s_areas[1] = 0;
    s_pieces = 0;
    s_frames = 0;
    s_since_us = now;
}

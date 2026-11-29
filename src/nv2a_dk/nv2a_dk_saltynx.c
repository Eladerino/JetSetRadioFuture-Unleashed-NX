/*
 * nv2a_dk_saltynx.c -- SaltyNX overlay writer: fps + resolution into
 * SaltyNX's shared page, so Status Monitor Overlay / Horizon OC Monitor
 * can show this title's frame rate and render resolution.
 *
 * Why the host writes it: SaltyNX's plugins never load into a homebrew
 * title, so nothing fills the blocks for JSRF; the host writes them
 * itself, a few stores into mapped memory per present. Without SaltyNX
 * this does nothing: one log line, then silent, and the connect is not
 * retried within the session (the 600-present retry applies only after
 * a mapped page is lost, so a late-appearing SaltyNX can still be
 * picked up after a loss).
 *
 * Provenance: written fresh from the SaltyNX protocol as SaltyNX itself
 * defines it -- the NxFpsSharedBlock field order in
 * saltysd_core/source/NX-FPS.cpp (masagrator/SaltyNX), the SaltySD
 * service interface in include/SaltyNX.h (masagrator/
 * Status-Monitor-Overlay: port "SaltySD", command 7 the page's handle,
 * 6 reserves room, 0 ends the session, 10 the display refresh rate),
 * the ReverseNX block magic in saltysd_core/source/ReverseNX.cpp, and
 * the per-second fps / tick-ring / resolution-table semantics in
 * NX-FPS's PostFrame. The block layout (magic, field order, sizes) is a
 * compatibility fact, not expression. No Shadow-nx code is copied:
 * Shadow is GPL-3.0, JSRF is MIT; only the mechanism described in its
 * header (find-or-reserve the two blocks, write fps / fps_avg / frame
 * intervals / render+viewport calls / frame number every present, fps
 * counts once a second) is re-implemented here, from the protocol docs.
 *
 * The switch: options.txt `saltynx_overlay` (env RECOMP_DK_ + SALTYNX
 * + _OVERLAY, kept as two adjacent literals below so no space can creep
 * between SALTY and NX). Off unless the variable says 1: Boot 4 showed
 * the wedged SaltySD connect stalls the engine even from a background
 * thread, so the writer ships off. No menu row: this is polish, not a feature.
 *
 * What is written, and what is never touched: every present the writer
 * stores the frame interval into the 10-tick ring, bumps the render and
 * viewport call tables once (one render-target set + one viewport set
 * per frame, the same shape NX-FPS records), sets plugin_active (the
 * heartbeat the overlay clears and expects back within 100 ms) and the
 * frame number. Once a second it stores fps (presents in the last
 * second) and fps_avg (tick frequency over the mean of the tick ring)
 * from its own counting of the same presents the corner counter sees,
 * and resets the call tables. The control fields are never written
 * after init -- fps_locked / fps_mode / zero_sync / patch_applied /
 * force_* / fps_locked_docked / expected_set_buffers /
 * read_speed_per_second stay as the block was found, so an overlay's
 * lock request is never clobbered. The ReverseNX-RT block is only
 * written when this writer reserved it itself (def = the system rules
 * the mode; is_docked follows the live output height); a block
 * ReverseNX-RT owns is left alone.
 *
 * Threading: the connect runs on a background thread, spawned lazily
 * on the first present, so a wedged SaltySD service can never stall
 * present() (Boot 1: the present-thread connect hung on frame 1 and the
 * title never reached its main loop). The only cross-thread state is
 * s_connected / s_connect_failed, published with __atomic release /
 * acquire; the connect thread writes the page and block pointers before
 * the release store, and present() reads them only after the acquire
 * load sees the page mapped. The per-present writes still run on the
 * present thread alone, and a failed connect is never retried within
 * the session. A background thread wedged in the service call simply
 * never resolves; present() keeps returning immediately.
 */
#include "nv2a_dk_saltynx.h"

#include <switch.h>

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The switch: off unless the variable says 1. */
#define DK_SALTYNX_ENV "RECOMP_DK_SALTY" "NX_OVERLAY"

/* SaltySD service commands (SaltyNX.h: 0 ends the session, 6 reserves
 * room and returns its offset, 7 returns the page's handle, 10 reads
 * the display refresh rate). Every command carries the pid. */
enum {
    SALTY_CMD_TERM = 0,
    SALTY_CMD_RESERVE = 6,
    SALTY_CMD_PAGE = 7,
    SALTY_CMD_REFRESH = 10,
};

#define SALTY_PAGE_SIZE 0x1000u
#define SALTY_FPS_BLOCK_SIZE 174u
#define SALTY_FPS_RESERVE_SIZE 310u /* newer SaltyNX appends statistics past byte 174; reserve room for them */
#define SALTY_NXRT_BLOCK_SIZE 9u
#define SALTY_FPS_MAGIC 0x465053u
#define SALTY_NXRT_MAGIC 0x5452584Eu /* "NXRT" */
#define SALTY_RETRY_PRESENTS 600u    /* ~10 s at 60 fps between connect attempts */

/* NxFpsSharedBlock, up to the fields the overlays read (174 bytes).
 * Packed: the wire layout has no padding (fps_avg sits at byte 5). */
typedef struct {
    uint16_t width, height, calls;
} __attribute__((packed)) dk_salty_res_t;

typedef struct {
    uint32_t magic;                                  /* 0x465053 */
    uint8_t fps;
    float fps_avg;
    bool plugin_active; /* the overlay clears it and expects it back within 100 ms */
    uint8_t fps_locked, fps_mode, zero_sync, patch_applied;
    uint8_t api;                                     /* 1 NVN, 2 EGL, 3 Vulkan */
    uint32_t fps_ticks[10];                          /* system ticks between the last ten frames */
    uint8_t buffers, set_buffers, active_buffers, set_active_buffers;
    bool display_sync;
    dk_salty_res_t render_calls[8];
    dk_salty_res_t viewport_calls[8]; /* calls 0xFFFF is the overlay's question: never written */
    bool force_original_refresh_rate, dont_force_60_in_docked, force_suspend;
    uint8_t current_refresh_rate;
    float read_speed_per_second;
    uint8_t fps_locked_docked;
    uint64_t frame_number;
    int8_t expected_set_buffers;
} __attribute__((packed)) dk_salty_fps_t;

/* ReverseNX-RT's shared block (9 bytes). */
typedef struct {
    uint32_t magic; /* "NXRT" */
    bool is_docked;     /* the mode picked in its overlay */
    bool def;           /* "Controlled by system": the real mode rules */
    bool plugin_active; /* the game asked for the mode */
    uint8_t res;
    bool was_ddr_used;
} __attribute__((packed)) dk_salty_nxrt_t;

/* The wire sizes are the contract: if either drifts, the overlay reads
 * the wrong bytes. */
typedef char dk_salty_fps_size_check[sizeof(dk_salty_fps_t) == SALTY_FPS_BLOCK_SIZE ? 1 : -1];
typedef char dk_salty_nxrt_size_check[sizeof(dk_salty_nxrt_t) == SALTY_NXRT_BLOCK_SIZE ? 1 : -1];

/* Present-thread state, plus the connect handshake (see the header
 * comment above). s_connected / s_connect_failed are the only words
 * shared with the connect thread, always via __atomic release /
 * acquire; everything else below is present-thread-only. */
static int s_enabled = -1;      /* -1 unread */
static int s_tried;             /* a connect has been attempted at least once */
static int s_logged_absent;     /* the one "no SaltyNX" line is out */
static int s_connected;         /* the page is mapped and the blocks placed */
static int s_connect_started;   /* the background connect thread is running */
static int s_connect_failed;    /* the connect failed; never retry this session */
static pthread_t s_connect_thread;
static uint32_t s_retry_presents;
static uint8_t *s_page;         /* the mapped 4 KB page */
static SharedMemory s_shmem;
static volatile dk_salty_fps_t *s_fps;   /* NULL until the block is placed */
static volatile dk_salty_nxrt_t *s_nxrt; /* NULL until the block is placed */
static uint64_t s_fps_off, s_nxrt_off;
static int s_nxrt_ours;         /* this writer reserved the block, so it may update is_docked */
static uint8_t s_refresh_rate = 60;
static uint64_t s_prev_tick;    /* system tick of the last present, 0 = none */
static uint64_t s_second_start; /* tick the current fps second began at */
static uint32_t s_second_count; /* presents in the current second */
static uint32_t s_tick_ring[10];
static unsigned s_tick_i, s_tick_n;

/* ── SaltySD session ─────────────────────────────────────────────── */

static Result salty_reserve(Service *srv, uint64_t size, uint64_t *offset)
{
    struct { uint64_t size; uint32_t reserved[2]; } in = { size, { 0, 0 } };
    struct { uint64_t result; uint64_t offset; } out;
    Result rc = serviceDispatchInOut(srv, SALTY_CMD_RESERVE, in, out, .in_send_pid = true);
    if (R_FAILED(rc))
        return rc;
    if (R_FAILED(out.result))
        return out.result;
    *offset = out.offset;
    return 0;
}

static Result salty_page_handle(Service *srv, Handle *handle)
{
    struct { uint32_t reserved[4]; } in = { { 0, 0, 0, 0 } };
    struct { uint64_t result; uint64_t reserved[2]; } out;
    Handle h = INVALID_HANDLE;
    Result rc = serviceDispatchInOut(srv, SALTY_CMD_PAGE, in, out,
        .in_send_pid = true,
        .out_handle_attrs = { .attr0 = SfOutHandleAttr_HipcCopy },
        .out_handles = &h);
    if (R_FAILED(rc))
        return rc;
    if (R_FAILED(out.result))
        return out.result;
    *handle = h;
    return 0;
}

static Result salty_refresh(Service *srv, uint8_t *refresh)
{
    struct { uint64_t zero; uint64_t reserved; } in = { 0, 0 };
    struct { uint64_t result; uint64_t refresh_rate; uint64_t reserved; } out;
    Result rc = serviceDispatchInOut(srv, SALTY_CMD_REFRESH, in, out, .in_send_pid = true);
    if (R_FAILED(rc))
        return rc;
    if (R_FAILED(out.result))
        return out.result;
    *refresh = (uint8_t)out.refresh_rate;
    return 0;
}

static void salty_term(Service *srv)
{
    /* 0xf601 is the session-already-gone answer; either way the session
     * ends here and the handle is closed below. */
    struct { uint64_t result; } out;
    serviceDispatchOut(srv, SALTY_CMD_TERM, out, .in_send_pid = true);
}

/* ── Block placement ─────────────────────────────────────────────── */

/* First 4-byte-aligned match for the magic in the page, or NULL. The
 * overlay finds the block the same way, so a block found here is the
 * one it reads; a stale block from an earlier title is adopted, not
 * duplicated -- this writer's fresh values replace its stale ones. */
static volatile dk_salty_fps_t *salty_find_fps(void)
{
    uint32_t off;
    for (off = 0; off + SALTY_FPS_BLOCK_SIZE <= SALTY_PAGE_SIZE; off += 4) {
        uint32_t magic;
        memcpy(&magic, s_page + off, sizeof magic);
        if (magic == SALTY_FPS_MAGIC)
            return (volatile dk_salty_fps_t *)(s_page + off);
    }
    return NULL;
}

static volatile dk_salty_nxrt_t *salty_find_nxrt(void)
{
    uint32_t off;
    for (off = 0; off + SALTY_NXRT_BLOCK_SIZE <= SALTY_PAGE_SIZE; off += 4) {
        uint32_t magic;
        memcpy(&magic, s_page + off, sizeof magic);
        if (magic == SALTY_NXRT_MAGIC)
            return (volatile dk_salty_nxrt_t *)(s_page + off);
    }
    return NULL;
}

/* One connect attempt: a single short session (reserve, page handle,
 * refresh rate, term), then the page stays mapped on the copied handle.
 * Returns 0 with s_fps placed, or -1 with nothing held. */
static int salty_connect(void)
{
    Service srv;
    Result rc = smGetService(&srv, "SaltySD");
    uint64_t fps_off = 0, nxrt_off = 0;
    Handle page_handle = INVALID_HANDLE;
    uint8_t refresh = 60;
    if (R_FAILED(rc))
        return -1;
    rc = salty_reserve(&srv, SALTY_FPS_RESERVE_SIZE, &fps_off);
    if (R_SUCCEEDED(rc))
        rc = salty_reserve(&srv, SALTY_NXRT_BLOCK_SIZE, &nxrt_off);
    if (R_SUCCEEDED(rc))
        rc = salty_page_handle(&srv, &page_handle);
    if (R_SUCCEEDED(rc)) {
        /* A refresh rate the service will not give is not fatal: 60 is
         * the panel's rate in the hand and on most docks. */
        uint8_t r = 0;
        if (R_SUCCEEDED(salty_refresh(&srv, &r)) && r)
            refresh = r;
    }
    salty_term(&srv);
    serviceClose(&srv);
    if (R_FAILED(rc)) {
        if (page_handle != INVALID_HANDLE)
            svcCloseHandle(page_handle);
        return -1;
    }
    /* The reserved room has to fit the page; the scan below may find a
     * block elsewhere, but the fallback offset must be usable. */
    if (fps_off + SALTY_FPS_BLOCK_SIZE > SALTY_PAGE_SIZE) {
        svcCloseHandle(page_handle);
        return -1;
    }
    memset(&s_shmem, 0, sizeof s_shmem);
    shmemLoadRemote(&s_shmem, page_handle, SALTY_PAGE_SIZE, Perm_Rw);
    s_page = shmemGetAddr(&s_shmem);
    if (!s_page) {
        shmemClose(&s_shmem);
        return -1;
    }
    s_refresh_rate = refresh;
    s_fps_off = fps_off;
    s_nxrt_off = nxrt_off;

    s_fps = salty_find_fps();
    if (!s_fps) {
        /* No block yet: claim the reserved room (checked to fit above). */
        volatile dk_salty_fps_t *fresh;
        fresh = (volatile dk_salty_fps_t *)(s_page + fps_off);
        memset((void *)fresh, 0, SALTY_FPS_BLOCK_SIZE);
        fresh->magic = SALTY_FPS_MAGIC;
        s_fps = fresh;
    } else {
        /* Adopted: zero only the measurements, never the control
         * fields (an overlay's lock request lives there). */
        s_fps_off = (uint64_t)((const uint8_t *)s_fps - s_page);
        s_fps->fps = 0;
        s_fps->fps_avg = 0.0f;
        memset((void *)s_fps->fps_ticks, 0, sizeof s_fps->fps_ticks);
        memset((void *)s_fps->render_calls, 0, sizeof s_fps->render_calls);
        memset((void *)s_fps->viewport_calls, 0, sizeof s_fps->viewport_calls);
        s_fps->frame_number = 0;
    }
    /* Writer-owned identity, whichever branch placed the block. */
    s_fps->api = 1; /* NVN: deko3d is Nintendo's native graphics API */
    s_fps->buffers = 3; /* SWAP_IMAGES in nv2a_dk.c */
    s_fps->set_buffers = 0; /* this title never changes the active count */
    s_fps->active_buffers = 3;
    s_fps->current_refresh_rate = s_refresh_rate;

    s_nxrt = salty_find_nxrt();
    s_nxrt_ours = 0;
    if (!s_nxrt) {
        if (nxrt_off + SALTY_NXRT_BLOCK_SIZE <= SALTY_PAGE_SIZE) {
            volatile dk_salty_nxrt_t *fresh = (volatile dk_salty_nxrt_t *)(s_page + nxrt_off);
            memset((void *)fresh, 0, SALTY_NXRT_BLOCK_SIZE);
            fresh->magic = SALTY_NXRT_MAGIC;
            fresh->def = true; /* controlled by the system: the real mode rules */
            s_nxrt = fresh;
            s_nxrt_ours = 1;
        }
        /* A missing ReverseNX block is not fatal: the fps block is the
         * one Status Monitor reads. */
    } else {
        /* ReverseNX-RT owns it: read-only from here. */
        s_nxrt_off = (uint64_t)((const uint8_t *)s_nxrt - s_page);
    }
    return 0;
}

/* The connect, on its own thread: present() must never wait on the
 * SaltySD service. On success the mapped line prints and the page is
 * published (release); on failure the absent line prints once and the
 * failure is published instead, so present() never retries it. A thread
 * wedged in the service call simply never publishes either. */
static void *salty_connect_thread(void *arg)
{
    (void)arg;
    if (salty_connect() == 0) {
        fprintf(stderr, "  [DK] SaltyNX: overlay page mapped, fps block at +%llu,"
                " ReverseNX block at +%llu%s\n",
                (unsigned long long)s_fps_off,
                (unsigned long long)(s_nxrt ? s_nxrt_off : 0),
                s_nxrt ? "" : " (none)");
        __atomic_store_n(&s_connected, 1, __ATOMIC_RELEASE);
    } else {
        if (!s_logged_absent) {
            s_logged_absent = 1;
            fprintf(stderr, "  [DK] SaltyNX: no SaltyNX shared page;"
                    " Status Monitor Overlay will not see this title's fps\n");
        }
        __atomic_store_n(&s_connect_failed, 1, __ATOMIC_RELEASE);
    }
    return NULL;
}

/* One call in a resolution table: the bucket for (w, h), or the first
 * empty one. 0xFFFF calls is the overlay's question marker and is never
 * written, so the count saturates one below it. */
static void salty_bump_call(volatile dk_salty_res_t *calls, uint32_t w, uint32_t h)
{
    unsigned i;
    uint16_t uw = w > 0xFFFFu ? 0xFFFFu : (uint16_t)w;
    uint16_t uh = h > 0xFFFFu ? 0xFFFFu : (uint16_t)h;
    if (!uw || !uh)
        return;
    for (i = 0; i < 8; i++) {
        if (calls[i].width == uw && calls[i].height == uh) {
            if (calls[i].calls < 0xFFFEu)
                calls[i].calls++;
            return;
        }
        if (!calls[i].width) {
            calls[i].width = uw;
            calls[i].height = uh;
            calls[i].calls = 1;
            return;
        }
    }
    /* Table full (8 resolutions): the frame counts nowhere, and the
     * overlay shows the fullest bucket, which is the common case. */
}

/* ── Per-present write ───────────────────────────────────────────── */

void dk_saltynx_present(uint32_t render_w, uint32_t render_h,
                        uint32_t view_w, uint32_t view_h)
{
    uint64_t now, freq;
    if (s_enabled < 0) {
        const char *e = getenv(DK_SALTYNX_ENV);
        s_enabled = (e && e[0] == '1');
    }
    if (!s_enabled)
        return;
    if (!__atomic_load_n(&s_connected, __ATOMIC_ACQUIRE)) {
        /* No page yet. Connect once, on a background thread: a wedged
         * SaltySD service must never stall present() (Boot 1). A failed
         * connect is never retried within the session; the 600-present
         * wait below applies only after a mapped page is lost. */
        if (__atomic_load_n(&s_connect_failed, __ATOMIC_ACQUIRE))
            return;
        if (!s_connect_started) {
            if (s_tried && ++s_retry_presents < SALTY_RETRY_PRESENTS)
                return;
            s_tried = 1;
            s_retry_presents = 0;
            s_connect_started = 1;
            if (pthread_create(&s_connect_thread, NULL,
                               salty_connect_thread, NULL) == 0) {
                pthread_detach(s_connect_thread);
            } else {
                /* Spawn failed: never fall back to a direct connect --
                 * that is the hang this change removes. Report once. */
                s_connect_started = 0;
                __atomic_store_n(&s_connect_failed, 1, __ATOMIC_RELEASE);
                if (!s_logged_absent) {
                    s_logged_absent = 1;
                    fprintf(stderr, "  [DK] SaltyNX: no SaltyNX shared page;"
                            " Status Monitor Overlay will not see this title's fps\n");
                }
            }
        }
        return;
    }
    if (!s_fps || s_fps->magic != SALTY_FPS_MAGIC) {
        /* The page was rewritten under us: drop out and let the retry
         * path place the blocks again (after the 600-present wait --
         * the only retry left in the writer). */
        fprintf(stderr, "  [DK] SaltyNX: shared page lost, will retry\n");
        __atomic_store_n(&s_connected, 0, __ATOMIC_RELEASE);
        s_fps = NULL;
        s_nxrt = NULL;
        s_connect_started = 0;
        s_retry_presents = 0;
        return;
    }

    now = armGetSystemTick();
    freq = armGetSystemTickFreq();
    if (s_prev_tick && now > s_prev_tick) {
        uint64_t delta = now - s_prev_tick;
        s_tick_ring[s_tick_i] = delta > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)delta;
        s_fps->fps_ticks[s_tick_i] = s_tick_ring[s_tick_i];
        s_tick_i = (s_tick_i + 1) % 10;
        if (s_tick_n < 10)
            s_tick_n++;
    }
    s_prev_tick = now;

    /* The second rolls over first, so this present counts into the
     * fresh second's tables. */
    if (s_second_start && now - s_second_start >= freq) {
        uint64_t sum = 0;
        unsigned i;
        for (i = 0; i < s_tick_n; i++)
            sum += s_tick_ring[i];
        s_fps->fps = (uint8_t)(s_second_count > 255 ? 255 : s_second_count);
        s_fps->fps_avg = s_tick_n ? (float)((double)freq / ((double)sum / (double)s_tick_n)) : 0.0f;
        memset((void *)s_fps->render_calls, 0, sizeof s_fps->render_calls);
        memset((void *)s_fps->viewport_calls, 0, sizeof s_fps->viewport_calls);
        /* Display sync follows the live switch, which the menu flips
         * by setenv; the shipped default is off (RECOMP_VSYNC=0). */
        {
            const char *e = getenv("RECOMP_VSYNC");
            s_fps->display_sync = (e && e[0] == '1');
        }
        s_fps->current_refresh_rate = s_refresh_rate;
        if (s_nxrt && s_nxrt_ours)
            s_nxrt->is_docked = (view_h >= 1080);
        s_second_start = now;
        s_second_count = 0;
    } else if (!s_second_start) {
        s_second_start = now;
    }

    s_fps->plugin_active = true; /* heartbeat: the overlay clears it, expects it back < 100 ms */
    s_fps->frame_number++;
    salty_bump_call(s_fps->render_calls, render_w, render_h);
    salty_bump_call(s_fps->viewport_calls, view_w, view_h);
    s_second_count++;
}

/*
 * The renderer's host-facing API for the Deko3D build.
 *
 * Code outside the renderer calls a handful of renderer functions by name:
 * port/main.c hands the renderer the collected shader seed,
 * nv2a_pb_exec_dk.c asks whether logging is quiet, and
 * port/recomp_manual.c drives its widescreen work off the renderer's
 * wide state. In the OpenGL build src/nv2a_gl/nv2a_gl.c
 * answers all of these; the Deko3D build does not link that file, so this
 * one answers them here, with the same option semantics on Switch. It is
 * compiled only into Deko3D builds (src/kernel/CMakeLists.txt), so the
 * OpenGL build's own definitions are never duplicated.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the shader seed (port/main.c) -------------------------------------
 * The seed is a list of shaders collected by playing the game, which the
 * OpenGL renderer uses to build its shader cache ahead of time. The
 * Deko3D renderer builds its pack from the game's own XBE instead
 * (dk_compile.c) and has no seed import, so the bytes are kept, unused,
 * for parity with the OpenGL build's hand-off. */
static const void *s_seed_data;
static size_t      s_seed_len;

void nv2a_set_shader_seed(const void *data, size_t len)
{
    s_seed_data = data;
    s_seed_len = len;
    (void)s_seed_data;
    (void)s_seed_len;
}

/* ---- quiet logging (src/kernel/nv2a_pb_exec_dk.c) -----------------------
 * RECOMP_QUIET=1 silences the executor's unhandled-method notes and its
 * report. Read once; options.txt lines reach this code as environment
 * variables, as everywhere else in the port. */
int xbox_log_quiet(void)
{
    static int quiet = -1;
    if (quiet < 0) {
        const char *v = getenv("RECOMP_QUIET");
        quiet = (v && atoi(v) != 0) ? 1 : 0;
    }
    return quiet;
}

/* ---- widescreen state (port/recomp_manual.c) ----------------------------
 * The same state and readings as src/nv2a_gl/nv2a_gl.c, minus the window
 * and menu parts, which the Deko3D build does not have. On Switch the
 * loader turns options.txt's widescreen= line into RECOMP_WIDESCREEN
 * (port/switch/jsrf_switch.c), which is what decides here. */
static int g_wide = -1;

static float g_wide_aspect = 16.0f / 9.0f, g_wide_s = 0.75f;

void nv2a_set_wide_aspect(float a)
{
    if (!(a >= 16.0f / 9.0f)) a = 16.0f / 9.0f;     /* NaN too */
    if (a > 2.4f) a = 2.4f;
    if (a == g_wide_aspect) return;
    g_wide_s = (a == 16.0f / 9.0f) ? 0.75f : 4.0f / (3.0f * a);
    g_wide_aspect = a;
}

float nv2a_wide_aspect(void) { return g_wide_aspect; }
float nv2a_wide_squeeze(void) { return g_wide_s; }

int nv2a_widescreen(void)
{
    if (g_wide < 0) {
        const char *v = getenv("RECOMP_WIDESCREEN");
        if (v && *v) g_wide = atoi(v) != 0;
        else g_wide = 0;
        /* Merge migration (2026-11-15): the stretch look is part of
         * widescreen now, so a JSRF_WIDE_STRETCH=1 line left in an
         * options file from before the merge reads as widescreen on.
         * The Switch loader does the same to the environment itself;
         * this covers any start path that reaches here first. */
        if (!g_wide && (v = getenv("JSRF_WIDE_STRETCH")) != NULL && atoi(v) != 0)
            g_wide = 1;
        if ((v = getenv("RECOMP_WIDE_ASPECT")) != NULL && atof(v) > 0.0)
            nv2a_set_wide_aspect((float)atof(v));
    }
    return g_wide;
}

void nv2a_set_widescreen(int on) { g_wide = on ? 1 : 0; }

/* A title can keep a screen 4:3 (JSRF keeps its title and boot logos that
 * way); such a screen is not one the game side widened. Starts at 1: a
 * title that never says anything is widened throughout. */
static volatile int g_wide_scene = 1;

void nv2a_set_wide_scene(int on) { g_wide_scene = on ? 1 : 0; }

/* The stretch look is a state of its own again (2026-11-24, WIDE5 step 1):
 * the Nov 15 merge folded it into widescreen, which made nv2a_wide_scene()
 * false under every option combination by construction and killed the
 * guest-side widening. Three modes now, all through the existing pieces:
 * widescreen off is 4:3 letterbox; on with stretch on is the shipped
 * stretch fill; on with stretch off is true wide (the guest widens the
 * camera and present() un-squeezes). Stretch defaults ON -- the shipped
 * behaviour -- and is latched once from JSRF_WIDE_STRETCH (options.txt's
 * `stretch=` line, mapped by the Switch loader); the menu writes it live
 * via nv2a_set_wide_stretch(). A pre-merge JSRF_WIDE_STRETCH=1 line still
 * reads as widescreen on through the migration in nv2a_widescreen(). */
static int g_wide_stretch = -1;

int nv2a_wide_stretch(void)
{
    if (g_wide_stretch < 0) {
        const char *v = getenv("JSRF_WIDE_STRETCH");
        g_wide_stretch = !(v && atoi(v) == 0);
    }
    return g_wide_stretch;
}

void nv2a_set_wide_stretch(int on)
{
    g_wide_stretch = on ? 1 : 0;
    fprintf(stderr, "[WIDE] wide_stretch: latch=%d\n", g_wide_stretch);
}

int nv2a_wide_scene(void)
{
    return !nv2a_wide_stretch() && nv2a_widescreen() && g_wide_scene;
}

/* ---- widescreen squeeze mode (RECOMP_WS_MODE) ----------------------------
 * The squeeze (WIDESCREEN-SQUEEZE-DESIGN.md §0/§7) is the alternative
 * wide architecture, behind a mode switch so it can fly head-to-head
 * against the shipped classification. RECOMP_WS_MODE=squeeze selects
 * it; anything else (including absent) is classify, the shipped
 * behaviour. Latched once, like the other wide knobs. The renderer
 * (nv2a_dk.c) and the guest wrappers (port/recomp_manual.c) both read
 * it; neither may getenv() per draw or per call.
 *
 * RECOMP_WS_HUD / RECOMP_WS_HOLD43 are the squeeze's feature gates in
 * the explicit default-on form ("on unless the value is "0""), latched
 * once -- NOT nv2a_perf_switch: they are user-visible widescreen
 * gates, whose DK siblings (RECOMP_WIDE_HUD / RECOMP_WIDE_FILL /
 * RECOMP_WIDE_FX_FULL) already use this form, and a global perf
 * kill-switch must not silently un-place the HUD. */
int nv2a_ws_squeeze_mode(void)
{
    static int mode = -1;
    if (mode < 0) {
        const char *v = getenv("RECOMP_WS_MODE");
        mode = (v && !strcmp(v, "squeeze")) ? 1 : 0;
    }
    return mode;
}

int nv2a_ws_hud_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_WS_HUD");
        on = !(v && v[0] == '0');
    }
    return on;
}

int nv2a_ws_hold43_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_WS_HOLD43");
        on = !(v && v[0] == '0');
    }
    return on;
}

/* dk_bake.c -- off-console bake + byte-compare for the deko3d shader pack.
 *
 * The console builds dk_shaders.pak itself on first start (dk_compile.c):
 * every shader in the game's XBE, plus the keys earlier runs recorded in
 * dk_keys.bin, each compiled by the same generators (dk_gen.c) through uam.
 * This host tool runs that same pipeline off the console, so a release can
 * ship a full pack and a fresh install skips the first-start compile hitch.
 *
 *   dk_bake bake --xbe default.xbe [--keys dk_keys.bin] --out dk_shaders.pak
 *   dk_bake verify --pack dk_shaders.pak [--xbe default.xbe] [--keys dk_keys.bin]
 *
 * `bake` writes the pack in the documented format (nv2a_dk_pack.h): the
 * 'DKPK' header, the generator-stamp entry first, then one entry per shader
 * (kind, DKSH size, key, DKSH module), entries sorted by kind then key so
 * the same inputs always produce the same bytes. `verify` rebuilds the same
 * keys on the host and compares each DKSH module byte-for-byte with the
 * pack's, reporting identical / different / missing / extra counts.
 *
 * The byte-identical check only means something when the DKSH output is
 * deterministic -- same key, same bytes, host vs console and run vs run.
 * Bake the same inputs twice and compare the packs (`cmp`): if they differ,
 * the check is not deliverable and the verify half degrades to "loads and
 * the shader count matches". A pack whose stamp is not this build's is
 * reported, not failed: it was made by other generators, so its modules
 * may differ for exactly that reason -- the console would rebuild it anew.
 *
 * Mechanism note: the bake/verify pipeline shape (bake the cache
 * off-console, compare a console-made cache byte-for-byte, ship the baked
 * cache in the release) follows the description of Shadow-nx's
 * tools/bake_shaders.sh; the code here is fresh, written against JSRF's
 * own pack format and generators. JSRF's generators emit GLSL directly
 * (dk_shadergen.c), so there is no SPIR-V stage. Shadow-nx is GPL-3.0;
 * nothing of it is copied here. JSRF is MIT.
 *
 * The generators read RECOMP_VSH_MUL_ZERO (dk_shadergen.c); the console
 * leaves it unset unless options.txt sets it, so the tool forces the
 * default off at startup -- a bake must match a default console, not the
 * operator's shell.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "nv2a_dk_pack.h"
#include "dk_gen.h"
#include "dk_xbe_scan.h"
#include "uam.h"

#define VS_WORDS_MAX (136u * 4u)         /* a vertex program: 136 slots x 4 words */
#define GLSL_CAP (320u * 1024u)          /* dk_compile.c's scratch size */

/* ── Jobs: one shader to build ─────────────────────────────────────── */

typedef struct {
    uint32_t kind;                       /* 0 vertex program, 1 combiner setup */
    uint32_t alpha;                      /* fragment: 1 with the alpha test, 0 without */
    uint64_t key;
    uint32_t start, n;                   /* vertex: slots */
    uint32_t words[VS_WORDS_MAX];        /* vertex: n * 4; fragment: 37 */
} Job;

static Job *s_jobs;
static size_t s_njobs, s_capjobs;

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) {
        fprintf(stderr, "dk_bake: out of memory\n");
        exit(1);
    }
    return p;
}

static void *xrealloc(void *p, size_t n)
{
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fprintf(stderr, "dk_bake: out of memory\n");
        exit(1);
    }
    return q;
}

/* The vertex key, as the console computes it (dk_compile.c queue_vs): the
 * words in a 136-slot program at `start`, hashed with (start, n). */
static uint64_t vs_key(uint32_t start, uint32_t n, const uint32_t *words)
{
    static uint32_t prog[136][4];
    memset(prog, 0, sizeof prog);
    memcpy(prog[start], words, (size_t)n * 16);
    return dk_vs_key(start, n, (const uint32_t (*)[4])prog);
}

/* Add a job unless one with the same kind, alpha build and key is already
 * queued. Returns 1 if it was new. */
static int job_add(uint32_t kind, uint32_t alpha, uint64_t key,
                   uint32_t start, uint32_t n, const uint32_t *words, uint32_t nwords)
{
    size_t i;
    Job *j;
    for (i = 0; i < s_njobs; i++)
        if (s_jobs[i].kind == kind && s_jobs[i].alpha == alpha && s_jobs[i].key == key)
            return 0;
    if (s_njobs == s_capjobs) {
        s_capjobs = s_capjobs ? s_capjobs * 2 : 64;
        s_jobs = (Job *)xrealloc(s_jobs, s_capjobs * sizeof *s_jobs);
    }
    j = &s_jobs[s_njobs++];
    memset(j, 0, sizeof *j);
    j->kind = kind;
    j->alpha = alpha;
    j->key = key;
    j->start = start;
    j->n = n;
    memcpy(j->words, words, (size_t)nwords * 4);
    return 1;
}

static int job_add_vs(uint32_t start, uint32_t n, const uint32_t *words)
{
    if (start >= 136 || !n || n > 136 - start)
        return 0;
    return job_add(0, 0, vs_key(start, n, words), start, n, words, n * 4);
}

/* A combiner setup, in both builds -- with the alpha test, then without
 * (dk_compile.c queue_fs) -- unless each half is already queued. */
static int job_add_fs(const uint32_t *words)
{
    int added = 0;
    added += job_add(1, 1, dk_key_hash(DK_KEY_FS, words, DK_FS_KEY_WORDS),
                     0, 0, words, DK_FS_KEY_WORDS);
    added += job_add(1, 0, dk_key_hash(DK_KEY_FS_NOAT, words, DK_FS_KEY_WORDS),
                     0, 0, words, DK_FS_KEY_WORDS);
    return added;
}

/* ── Key sources ───────────────────────────────────────────────────── */

static void scan_vs_cb(void *ctx, uint32_t start, uint32_t n, const uint32_t *words)
{
    (void)ctx;
    job_add_vs(start, n, words);
}

static void scan_fs_cb(void *ctx, const uint32_t *words)
{
    (void)ctx;
    job_add_fs(words);
}

static uint8_t *read_all(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *p;
    long n;
    *size = 0;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = n > 0 ? (uint8_t *)xmalloc((size_t)n) : NULL;
    if (p && fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p);
        p = NULL;
    }
    fclose(f);
    if (p)
        *size = (size_t)n;
    return p;
}

/* The XBE whole: its header and every section's bytes inside the file
 * (dk_compile.c xbe_complete). */
static int xbe_complete(const uint8_t *d, size_t size)
{
    uint32_t base, nsec, sec, i;
    if (size < 0x178 || memcmp(d, "XBEH", 4))
        return 0;
    memcpy(&base, d + 0x104, 4);
    memcpy(&nsec, d + 0x11C, 4);
    memcpy(&sec, d + 0x120, 4);
    if (sec < base || nsec > 64 || sec - base > size || nsec * 56u > size - (sec - base))
        return 0;
    sec -= base;
    for (i = 0; i < nsec; i++) {
        uint32_t raw, rsize;
        memcpy(&raw, d + sec + i * 56 + 12, 4);
        memcpy(&rsize, d + sec + i * 56 + 16, 4);
        if (raw > size || rsize > size - raw)
            return 0;
    }
    return 1;
}

static int collect_xbe(const char *path)
{
    size_t size;
    uint8_t *x = read_all(path, &size);
    size_t before = s_njobs;
    if (!x) {
        fprintf(stderr, "dk_bake: cannot read XBE %s\n", path);
        return 0;
    }
    if (!xbe_complete(x, size)) {
        fprintf(stderr, "dk_bake: %s is not a whole XBE\n", path);
        free(x);
        return 0;
    }
    dk_scan_xbe(x, size, scan_vs_cb, scan_fs_cb, NULL);
    free(x);
    fprintf(stderr, "dk_bake: %s: %zu shaders queued from the XBE\n", path, s_njobs - before);
    return 1;
}

/* dk_keys.bin's records (dk_compile.c queue_key_file): 'VSK1' start, n,
 * n x 4 words; 'FSK1' 37, 37 words. A malformed record ends the walk, as
 * on the console. */
static int collect_keys(const char *path)
{
    size_t size, n, at = 0, before = s_njobs;
    uint32_t *w;
    uint8_t *p = read_all(path, &size);
    if (!p) {
        fprintf(stderr, "dk_bake: cannot read keys file %s\n", path);
        return 0;
    }
    w = (uint32_t *)p;
    n = size / 4;
    while (at + 3 <= n) {
        if (w[at] == DK_KEY_VS && w[at + 1] < 136 && w[at + 2] <= 136
            && at + 3 + w[at + 2] * 4 <= n) {
            job_add_vs(w[at + 1], w[at + 2], &w[at + 3]);
            at += 3 + w[at + 2] * 4;
        } else if (w[at] == DK_KEY_FS && w[at + 1] == DK_FS_KEY_WORDS
                   && at + 2 + DK_FS_KEY_WORDS <= n) {
            job_add_fs(&w[at + 2]);
            at += 2 + DK_FS_KEY_WORDS;
        } else {
            break;
        }
    }
    free(p);
    fprintf(stderr, "dk_bake: %s: %zu shaders queued from the keys file\n", path, s_njobs - before);
    return 1;
}

/* ── Building one shader ───────────────────────────────────────────── */

/* A DKSH module of one program of `kind`, padded to 256 bytes as the
 * pack's entries are (dk_compile.c dksh_ok, same layout: magic, control
 * size, code size, programs offset, program type). */
static int dksh_ok(const uint8_t *d, uint32_t size, uint32_t kind)
{
    uint32_t h[6], p[6];
    if (size < 256 || (size & 255))
        return 0;
    memcpy(h, d, sizeof h);
    if (h[0] != 0x48534B44u || h[2] > size || h[3] > size - h[2] || h[4] > h[2]
        || sizeof p > h[2] - h[4])
        return 0;
    memcpy(p, d + h[4], sizeof p);
    return p[0] == kind;
}

static char *s_glsl;

static uint8_t *build_job(const Job *j, uint32_t *size)
{
    uint8_t *d;
    if (j->kind == 0) {
        if (dk_gen_vs(j->start, j->n, j->words, s_glsl, GLSL_CAP) < 0)
            return NULL;
        d = (uint8_t *)uam_compile_dksh(UAM_STAGE_VERTEX, s_glsl, size);
    } else {
        if (dk_gen_fs(j->words, (int)j->alpha, s_glsl, GLSL_CAP) < 0)
            return NULL;
        d = (uint8_t *)uam_compile_dksh(UAM_STAGE_FRAGMENT, s_glsl, size);
    }
    if (!d || !dksh_ok(d, *size, j->kind)) {
        free(d);
        return NULL;
    }
    return d;
}

static int cmp_job(const void *a, const void *b)
{
    const Job *x = (const Job *)a, *y = (const Job *)b;
    if (x->kind != y->kind)
        return x->kind < y->kind ? -1 : 1;
    if (x->key != y->key)
        return x->key < y->key ? -1 : 1;
    return 0;
}

/* ── The pack file ─────────────────────────────────────────────────── */

typedef struct {
    uint32_t kind, size;
    uint64_t key;
    size_t off;                          /* module bytes in the file image */
} PackEntry;

static uint8_t *s_pack;
static size_t s_pack_size;
static PackEntry *s_entries;
static size_t s_nentries;
static uint64_t s_pack_stamp;
static int s_pack_has_stamp;

/* Read a pack: magic/version checked, stamp read, entries walked the way
 * pack_read walks them (whole entries only, count from the header). */
static int pack_read(const char *path)
{
    size_t size, at = 12, i, count;
    uint8_t *p = read_all(path, &size);
    if (!p) {
        fprintf(stderr, "dk_bake: cannot read pack %s\n", path);
        return 0;
    }
    if (size < 12 || ((uint32_t *)p)[0] != DK_PACK_MAGIC
        || ((uint32_t *)p)[1] != DK_PACK_VERSION) {
        fprintf(stderr, "dk_bake: %s is not a version %u shader pack\n", path, DK_PACK_VERSION);
        free(p);
        return 0;
    }
    count = ((uint32_t *)p)[2];
    s_pack_has_stamp = 0;
    s_pack_stamp = 0;
    if (count && size >= 28 && ((uint32_t *)p)[3] == DK_PACK_STAMP) {
        memcpy(&s_pack_stamp, p + 20, 8);
        s_pack_has_stamp = 1;
    }
    s_pack = p;
    s_pack_size = size;
    s_entries = (PackEntry *)xmalloc((count ? count : 1) * sizeof *s_entries);
    s_nentries = 0;
    for (i = 0; i < count && at + 16 <= size; i++) {
        uint32_t kind, n;
        uint64_t key;
        memcpy(&kind, p + at, 4);
        memcpy(&n, p + at + 4, 4);
        memcpy(&key, p + at + 8, 8);
        if (at + 16 + n > size)
            break;
        if (kind <= 1) {
            s_entries[s_nentries].kind = kind;
            s_entries[s_nentries].size = n;
            s_entries[s_nentries].key = key;
            s_entries[s_nentries].off = at + 16;
            s_nentries++;
        }
        at += 16 + n;
    }
    if (i < count)
        fprintf(stderr, "dk_bake: %s ends early (%zu of %zu entries walked)\n", path, i, count);
    return 1;
}

static const PackEntry *pack_find(uint32_t kind, uint64_t key)
{
    size_t i;
    for (i = 0; i < s_nentries; i++)
        if (s_entries[i].kind == kind && s_entries[i].key == key)
            return &s_entries[i];
    return NULL;
}

static int write_u32(FILE *f, uint32_t v) { return fwrite(&v, 4, 1, f) == 1; }
static int write_u64(FILE *f, uint64_t v) { return fwrite(&v, 8, 1, f) == 1; }

/* ── Modes ─────────────────────────────────────────────────────────── */

static int cmd_bake(const char *out_path)
{
    FILE *f;
    uint32_t failed = 0, nvs = 0, nfs = 0;
    size_t i;
    /* Build every shader first, so the header count is the count actually
     * written -- a failed shader leaves no hole in the pack. */
    uint8_t **mods;
    uint32_t *sizes;
    if (!s_njobs) {
        fprintf(stderr, "dk_bake bake: no shaders queued (give --xbe and/or --keys)\n");
        return 1;
    }
    qsort(s_jobs, s_njobs, sizeof *s_jobs, cmp_job);
    mods = (uint8_t **)xmalloc(s_njobs * sizeof *mods);
    sizes = (uint32_t *)xmalloc(s_njobs * sizeof *sizes);
    for (i = 0; i < s_njobs; i++) {
        sizes[i] = 0;
        mods[i] = build_job(&s_jobs[i], &sizes[i]);
        if (!mods[i]) {
            fprintf(stderr, "dk_bake: %s %016llx did not build\n",
                    s_jobs[i].kind ? "combiner setup" : "vertex program",
                    (unsigned long long)s_jobs[i].key);
            failed++;
        }
    }
    f = fopen(out_path, "wb");
    if (!f) {
        fprintf(stderr, "dk_bake: cannot write %s\n", out_path);
        return 1;
    }
    {
        uint32_t count = (uint32_t)(s_njobs - failed) + (DK_GEN_STAMP ? 1 : 0);
        if (!write_u32(f, DK_PACK_MAGIC) || !write_u32(f, DK_PACK_VERSION)
            || !write_u32(f, count)) {
            fprintf(stderr, "dk_bake: cannot write %s\n", out_path);
            fclose(f);
            return 1;
        }
    }
    if (DK_GEN_STAMP) {
        uint64_t stamp = DK_GEN_STAMP;
        if (!write_u32(f, DK_PACK_STAMP) || !write_u32(f, 0) || !write_u64(f, stamp)) {
            fprintf(stderr, "dk_bake: cannot write %s\n", out_path);
            fclose(f);
            return 1;
        }
    }
    for (i = 0; i < s_njobs; i++) {
        if (!mods[i])
            continue;
        if (!write_u32(f, s_jobs[i].kind) || !write_u32(f, sizes[i])
            || !write_u64(f, s_jobs[i].key) || fwrite(mods[i], 1, sizes[i], f) != sizes[i]) {
            fprintf(stderr, "dk_bake: cannot write %s\n", out_path);
            fclose(f);
            return 1;
        }
        free(mods[i]);
        if (s_jobs[i].kind) nfs++; else nvs++;
    }
    free(mods);
    free(sizes);
    if (fclose(f) != 0) {
        fprintf(stderr, "dk_bake: cannot write %s\n", out_path);
        return 1;
    }
    printf("dk_bake: baked %u vertex + %u fragment shaders (%u failed) into %s"
           " (stamp %016llx)\n", nvs, nfs, failed, out_path,
           (unsigned long long)DK_GEN_STAMP);
    return failed ? 1 : 0;
}

static int cmd_verify(void)
{
    uint32_t identical = 0, different = 0, missing = 0, extra = 0, failed = 0;
    size_t i, j;
    if (!s_njobs) {
        fprintf(stderr, "dk_bake verify: no shaders queued (give --xbe and/or --keys)\n");
        return 1;
    }
    if (s_pack_has_stamp) {
        printf("dk_bake: pack stamp %016llx, this build's %016llx: %s\n",
               (unsigned long long)s_pack_stamp, (unsigned long long)DK_GEN_STAMP,
               s_pack_stamp == DK_GEN_STAMP ? "match"
               : "MISMATCH -- the pack was made by other generators; differing modules are expected for the generators that changed, and the console would rebuild this pack anew");
    } else {
        printf("dk_bake: pack carries no stamp (a build without one takes any pack)\n");
    }
    qsort(s_jobs, s_njobs, sizeof *s_jobs, cmp_job);
    for (i = 0; i < s_njobs; i++) {
        uint32_t size = 0;
        const PackEntry *e;
        uint8_t *d = build_job(&s_jobs[i], &size);
        if (!d) {
            fprintf(stderr, "dk_bake: %s %016llx did not build on the host\n",
                    s_jobs[i].kind ? "combiner setup" : "vertex program",
                    (unsigned long long)s_jobs[i].key);
            failed++;
            continue;
        }
        e = pack_find(s_jobs[i].kind, s_jobs[i].key);
        if (!e) {
            missing++;
            if (missing <= 10)
                printf("dk_bake: missing: %s %016llx\n",
                       s_jobs[i].kind ? "fragment" : "vertex",
                       (unsigned long long)s_jobs[i].key);
        } else if (e->size != size
                   || memcmp(s_pack + e->off, d, size) != 0) {
            different++;
            if (different <= 10)
                printf("dk_bake: different: %s %016llx (pack %u bytes, host %u bytes)\n",
                       s_jobs[i].kind ? "fragment" : "vertex",
                       (unsigned long long)s_jobs[i].key, e->size, size);
        } else {
            identical++;
        }
        free(d);
    }
    for (j = 0; j < s_nentries; j++) {
        size_t k;
        int found = 0;
        for (k = 0; k < s_njobs; k++)
            if (s_jobs[k].kind == s_entries[j].kind && s_jobs[k].key == s_entries[j].key) {
                found = 1;
                break;
            }
        if (!found)
            extra++;
    }
    printf("dk_bake: identical %u, different %u, missing %u, extra %u, host build failures %u"
           " (pack holds %zu shaders)\n",
           identical, different, missing, extra, failed, s_nentries);
    if (different || missing)
        printf("dk_bake: VERIFY FAILED\n");
    else
        printf("dk_bake: VERIFY PASSED\n");
    return (different || missing || failed) ? 1 : 0;
}

static void usage(void)
{
    fprintf(stderr,
        "usage:\n"
        "  dk_bake bake --xbe default.xbe [--keys dk_keys.bin] --out dk_shaders.pak\n"
        "  dk_bake verify --pack dk_shaders.pak [--xbe default.xbe] [--keys dk_keys.bin]\n");
}

int main(int argc, char **argv)
{
    const char *xbe = NULL, *keys = NULL, *out = NULL, *pack = NULL;
    const char *mode;
    int i, rc;
    if (argc < 2) {
        usage();
        return 2;
    }
    mode = argv[1];
    if (strcmp(mode, "bake") != 0 && strcmp(mode, "verify") != 0) {
        usage();
        return 2;
    }
    for (i = 2; i + 1 < argc; i += 2) {
        if (strcmp(argv[i], "--xbe") == 0) xbe = argv[i + 1];
        else if (strcmp(argv[i], "--keys") == 0) keys = argv[i + 1];
        else if (strcmp(argv[i], "--out") == 0) out = argv[i + 1];
        else if (strcmp(argv[i], "--pack") == 0) pack = argv[i + 1];
        else {
            fprintf(stderr, "dk_bake: unknown option %s\n", argv[i]);
            usage();
            return 2;
        }
    }
    if (i != argc) {
        fprintf(stderr, "dk_bake: dangling option %s\n", argv[argc - 1]);
        usage();
        return 2;
    }
    if (strcmp(mode, "bake") == 0 && !out) {
        fprintf(stderr, "dk_bake bake: --out is required\n");
        usage();
        return 2;
    }
    if (strcmp(mode, "verify") == 0 && !pack) {
        fprintf(stderr, "dk_bake verify: --pack is required\n");
        usage();
        return 2;
    }
    /* The generators' default, as on the console: RECOMP_VSH_MUL_ZERO is
     * only ever set by a tester's options.txt, never by a release. */
    if (getenv("RECOMP_VSH_MUL_ZERO")) {
        unsetenv("RECOMP_VSH_MUL_ZERO");
        fprintf(stderr, "dk_bake: RECOMP_VSH_MUL_ZERO was set; ignored for the bake\n");
    }
    s_glsl = (char *)xmalloc(GLSL_CAP);
    if (xbe && !collect_xbe(xbe))
        return 1;
    if (keys && !collect_keys(keys))
        return 1;
    if (strcmp(mode, "bake") == 0) {
        rc = cmd_bake(out);
    } else {
        if (!pack_read(pack))
            return 1;
        rc = cmd_verify();
    }
    uam_shutdown();
    return rc;
}

/*
 * fps30 -- races at a steady 30 FPS, logic at 60 Hz. See fps30.h.
 */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "recomp/recomp_types.h"
#include "fps30.h"
#include "fps_cap.h"

void sub_000AB610(void);    /* InGameState render (thiscall, ret) */
void sub_000AD4A0(void);    /* InGameState tick */
typedef void (*fn_t)(void);
/* recomp_manual.c: the hook chain after this module (perf, ticktrace, fps_cap). */
fn_t recomp_lookup_manual_after_fps30(uint32_t xbox_va);

#ifdef OT_VK_PACE
void vkd_set_present_hz(double hz);     /* d3d8_vk_core.c */
#endif

#define APP_GLOBAL      0x001E3C7Cu
#define REAL_MAX_MS     50.0            /* never longer than this without a real render */

int g_fps30_on;

static struct {
    int    mode, pace;
    double work_ms, hold_s, miss_max;
    double freq;
    DWORD  tid;
    fn_t   next_render, next_tick;
    int    resolved;
    /* skipping */
    uint32_t acc;                       /* ticks seen by renders left out since the last real one */
    double   last_real;                 /* ms */
    unsigned long long n_real, n_skip, n_forced;
    /* adaptive */
    int      at60;
    double   tick_ema, ren_ema, score, cooldown, ok_from, at60_from;
    unsigned tries, drops;
    double   last_report;
} F;

static double now_ms(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / F.freq;
}

static void resolve(void)
{
    if (F.resolved) return;
    F.next_render = recomp_lookup_manual_after_fps30(0x000AB610u);
    F.next_tick = recomp_lookup_manual_after_fps30(0x000AD4A0u);
    F.resolved = 1;
}

static void call_render(uint32_t st)
{
    g_ecx = st;
    if (F.next_render) F.next_render(); else sub_000AB610();
}

/* The race's InGameState, on the game thread. */
static int applies(uint32_t st)
{
    uint32_t app = MEM32(APP_GLOBAL), vt;
    if (app < 0x1000u || st < 0x1000u || MEM32(app + 4u) != st) return 0;
    vt = MEM32(st);
    if (vt < 0x1000u || MEM32(vt + 0x18u) != 0x000AB610u) return 0;
    if (!F.tid) F.tid = GetCurrentThreadId();
    return GetCurrentThreadId() == F.tid;
}

static void pace(int race)
{
#ifdef OT_VK_PACE
    /* Kept alive by every real race render; it lapses by itself (0.25 s)
     * once the race is over, so the menus are never paced. */
    if (F.pace) vkd_set_present_hz(race && !F.at60 ? 30.0 : 0.0);
#else
    (void)race;
#endif
}

static void report(double now)
{
    if (now - F.last_report < 30000.0) return;
    F.last_report = now;
    fprintf(stderr, "[FPS30] race renders %llu, left out %llu (late, drawn anyway %llu)%s\n",
            F.n_real, F.n_skip, F.n_forced, F.mode == 3 ? (F.at60 ? ", at 60" : ", at 30") : "");
    fflush(stderr);
}

/* Adaptive 30/60 (OT_FPS30=3), after each real race render. ticks: the
 * ticks it follows (1 when on time at 60). */
static void adapt(double now, double ren_ms, uint32_t ticks, double since_last)
{
    double work60;
    if (F.mode != 3) return;
    if (since_last > 250.0) {           /* a load, a pause screen, a replay starting: measure afresh */
        F.ren_ema = 0.0;
        F.score = 0.0;
        F.ok_from = 0.0;
        return;
    }
    if (ren_ms < 100.0) F.ren_ema = F.ren_ema > 0.0 ? F.ren_ema * 0.9 + ren_ms * 0.1 : ren_ms;
    work60 = F.tick_ema + F.ren_ema;
    if (F.at60) {
        double stint = (now - F.at60_from) / 1000.0;
        F.score = F.score * 0.95 + (ticks > 1u ? (double)(ticks - 1u) : 0.0);
        if (F.score <= F.miss_max) return;
        F.cooldown = stint < 5.0 ? (F.cooldown * 2.0 > 30.0 ? 30.0 : F.cooldown * 2.0)
                   : stint > 20.0 ? 2.0 : F.cooldown;
        F.at60 = 0;
        F.drops++;
        F.score = 0.0;
        F.ok_from = 0.0;
        fprintf(stderr, "[FPS60] back to 30 after %.1f s at 60 (late frames; tick %.1f + render %.1f ms); "
                "next try after %.0f s (%u tries, %u drops)\n",
                stint, F.tick_ema, F.ren_ema, F.cooldown, F.tries, F.drops);
        fflush(stderr);
        return;
    }
    if (work60 >= F.work_ms || F.tick_ema <= 0.0) { F.ok_from = 0.0; return; }
    if (F.ok_from <= 0.0) F.ok_from = now;
    if ((now - F.ok_from) / 1000.0 < (F.hold_s > F.cooldown ? F.hold_s : F.cooldown)) return;
    F.at60 = 1;
    F.tries++;
    F.at60_from = now;
    F.score = 0.0;
    fprintf(stderr, "[FPS60] up to 60 (tick %.1f + render %.1f = %.1f ms)\n", F.tick_ema, F.ren_ema, work60);
    fflush(stderr);
}

/* ── hooks ─────────────────────────────────────────────────────── */

static void hook_render(void)
{
    uint32_t st = g_ecx, ticks, total;
    double now, t0, since;
    resolve();
    if (!applies(st)) { call_render(st); return; }
    now = now_ms();
    ticks = MEM32(st + 0x4Cu);
    total = F.acc + ticks;
    since = F.last_real > 0.0 ? now - F.last_real : 1e9;
    if (!F.at60 && total < 2u && (int32_t)MEM32(st + 0x6Cu) <= 0) {
        if (since < REAL_MAX_MS) {
            /* Left out: the game's own frame skip steps the audio for this
             * tick and draws nothing (al = 0); its tick is not counted again. */
            MEM32(st + 0x6Cu) = 1u;
            call_render(st);
            MEM32(st + 0x6Cu) = 0u;
            MEM32(st + 0x4Cu) = 0u;
            F.acc = total;
            F.n_skip++;
            return;
        }
        if (F.last_real > 0.0) F.n_forced++;
    }
    t0 = now;
    call_render(st);
    if (g_eax & 0xFFu) {                /* drawn (al = 1) */
        double t1 = now_ms();
        F.acc = 0;
        F.last_real = t1;
        F.n_real++;
        adapt(t1, t1 - t0, total, since);
        pace(1);
        report(t1);
    }
}

static void hook_tick(void)
{
    uint32_t st = g_ecx;
    double t0;
    resolve();
    if (F.mode != 3 || !applies(st)) {
        if (F.next_tick) F.next_tick(); else sub_000AD4A0();
        return;
    }
    t0 = now_ms();
    if (F.next_tick) F.next_tick(); else sub_000AD4A0();
    {
        double d = now_ms() - t0;
        if (d < 100.0) F.tick_ema = F.tick_ema > 0.0 ? F.tick_ema * 0.9 + d * 0.1 : d;
    }
}

static double env_num(const char *name, double def, double lo, double hi)
{
    const char *e = getenv(name);
    double v = e && *e ? atof(e) : def;
    return v < lo || v > hi ? def : v;
}

void fps30_init(void)
{
    const char *e = getenv("OT_FPS30");
    LARGE_INTEGER f;
#if defined(__SWITCH__)
    F.mode = e && *e ? atoi(e) : 2;
#else
    F.mode = e && *e ? atoi(e) : 0;
#endif
    if (F.mode != 2 && F.mode != 3) F.mode = 0;
    if (F.mode && g_fps_cap_on) {
        fprintf(stderr, "[FPS30] off: a frame rate cap above 60 is on (XBOX_FPS_CAP)\n");
        F.mode = 0;
    }
    if (!F.mode) {
        fprintf(stderr, "[FPS30] off: races render every tick (OT_FPS30=0)\n");
        return;
    }
    QueryPerformanceFrequency(&f);
    F.freq = (double)f.QuadPart;
    e = getenv("OT_FPS30_PACE");
    F.pace = !(e && e[0] == '0');
    F.work_ms = env_num("OT_FPS60_WORK", 13.0, 4.0, 16.6);
    F.hold_s = env_num("OT_FPS60_HOLD", 2.0, 0.2, 60.0);
    F.miss_max = env_num("OT_FPS60_MISS", 1.5, 0.5, 20.0);
    F.cooldown = 2.0;
    g_fps30_on = 1;
    fprintf(stderr, "[FPS30] races at %s, logic at 60 Hz (OT_FPS30=%d)%s\n",
            F.mode == 3 ? "30, 60 when there is time (adaptive)" : "a steady 30", F.mode,
#ifdef OT_VK_PACE
            F.pace ? "; frames shown on a 30 Hz grid" : "; no presentation grid (OT_FPS30_PACE=0)"
#else
            ""
#endif
            );
    if (F.mode == 3)
        fprintf(stderr, "[FPS60] up to 60 when tick + render stay under %.1f ms for %.1f s\n", F.work_ms, F.hold_s);
    fflush(stderr);
}

void (*fps30_lookup(unsigned int xbox_va))(void)
{
    if (!g_fps30_on) return 0;
    if (xbox_va == 0x000AB610u) return hook_render;
    if (xbox_va == 0x000AD4A0u && F.mode == 3) return hook_tick;
    return 0;
}

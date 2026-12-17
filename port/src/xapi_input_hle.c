/*
 * xapi_input_hle.c -- the title's XAPI controller functions, on the host.
 *
 * SSX Tricky links XAPI statically, so XInputGetState and friends are guest
 * code in the XPP section that drives the Xbox's own USB host controller and
 * XID driver. There is no USB hardware behind this port, so those functions
 * can never see a controller. They are replaced here, at their entry points,
 * by host code on top of xboxrecomp's Windows XInput layer
 * (xboxrecomp/src/input/xinput_device.c).
 *
 * The lifted bodies are still in recomp_0009.c, renamed `<name>_lifted`, so
 * the generated call sites and the dispatch table bind to the functions
 * below. Addresses and stack cleanup confirmed from the XBE (Ghidra names,
 * `ret N` of each body):
 *
 *   0x0017FF2C  XInitDevices(DWORD, PXDEVICE_PREALLOC_TYPE)      ret 8
 *               (0x00180C54 is a jmp thunk to it and stays lifted)
 *   0x00180916  XInputOpen(PXPP_DEVICE_TYPE, port, slot, poll)   ret 0x10
 *   0x0018098B  XInputClose(HANDLE)                              ret 4
 *   0x00180997  XInputGetCapabilities(HANDLE, PXINPUT_CAPS)      ret 8
 *   0x00180B89  XInputGetState(HANDLE, PXINPUT_STATE)            ret 8
 *   0x00180BFA  XInputSetState(HANDLE, PXINPUT_FEEDBACK)         ret 8
 *   0x00180C59  XGetDevices(PXPP_DEVICE_TYPE)                    ret 4
 *   0x00180C7B  XGetDeviceChanges(PXPP_DEVICE_TYPE, ins, rem)    ret 0xC
 *
 * Calling convention of a replacement: the caller pushed the arguments and a
 * dummy return address, so argument i is MEM32(g_esp + 4 + 4*i); the body
 * sets g_eax and pops return address plus arguments, as `ret N` would.
 *
 * Port 0 also takes the keyboard while the game window has focus, so the
 * title is drivable without a pad. Both the keyboard and the controller go
 * through the player's bindings (controls.c); by default Enter =
 * Start, Space = A, Esc = B, C = X, V = Y, Tab = Back, Q/E = triggers,
 * R/F = Black/White, X = L3, arrows = D-pad and left stick.
 */

#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "netplay/np_racebench.h"
#include <stdlib.h>

#include "recomp/recomp_types.h"
#include "controls.h"
#include "live_press.h"
#include "nv2a/nv2a_btnicons.h"         /* btnicons_menu_ab */

#ifndef XBOX_GUEST_REGS_IN_CPU /* else CPU registers: xbox_guest_regs.h */
extern __thread uint32_t g_eax;
#endif
uint32_t xbox_HeapAlloc(uint32_t size, uint32_t alignment);

/* The guest's XINPUT_STATE layout (Xbox: analog face buttons). */
typedef struct {
    WORD  wButtons;
    BYTE  bAnalogButtons[8];
    SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
} hle_pad_t;
typedef struct { DWORD dwPacketNumber; hle_pad_t Gamepad; } hle_state_t;

/* Pads are probed and rumbled through the host's XInput, the same calls
 * controls.c reads them with (Windows XInput; on Linux and the Switch,
 * port/src/posix/ot_pad.c). xboxrecomp's xbox_InputGetState/SetState were
 * used before: on the SDL builds their controller list is filled only by
 * xbox_InputInit, which nothing calls, so ports 1-3 never showed up (no
 * two-player choice) and rumble went nowhere. */
#include <xinput.h>

#define XPP_TYPE_GAMEPAD   0x0017FB40u   /* g_DeviceType_Gamepad */
#define NPORTS             4
#define ERR_NOT_CONNECTED  0x48Fu        /* ERROR_DEVICE_NOT_CONNECTED */
#define ERR_IO_PENDING     0x3E5u

static uint32_t g_handle[NPORTS];        /* guest VA of each open device */
static int      g_pad_present[NPORTS];
static DWORD    g_pad_checked[NPORTS];   /* GetTickCount of the last probe */

static void hle_return(uint32_t eax, unsigned arg_bytes)
{
    g_eax = eax;
    g_esp += 4 + arg_bytes;
}

static void hle_trace(const char *what, uint32_t a, uint32_t b)
{
    static LONG n = 0;
    if (InterlockedIncrement(&n) <= 24) {
        fprintf(stderr, "  [XINPUT] %s 0x%08X 0x%08X\n", what, a, b);
        fflush(stderr);
    }
}

/* XInputGetState on an empty slot is slow, so a slot that was empty is
 * re-probed at most once a second. */
static int pad_connected(unsigned port)
{
    DWORD now = GetTickCount();
    if (g_pad_present[port] || now - g_pad_checked[port] >= 1000) {
        XINPUT_STATE s;
        g_pad_checked[port] = now;
        g_pad_present[port] = (XInputGetState(port, &s) == ERROR_SUCCESS);
    }
    return g_pad_present[port];
}

/* XBOX_INPUT_HOST=0: ignore the physical pads and the keyboard (scripted
 * XBOX_INPUT_AUTOPRESS still works). XInput reads a pad whatever window has
 * focus, so someone playing while a test runs changes what the test measures
 * -- a skipped video moved every captured frame and made a crash appear in
 * some gate runs and not others. The audit tools set this. */
static int host_input_enabled(void)
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("XBOX_INPUT_HOST");
        v = !(e && e[0] == '0');
    }
    return v;
}

/* Test only: XBOX_INPUT_PAD2=1 plugs a virtual pad into port 1
 * that gets the same scripted presses as port 0, so a run can reach the
 * two-player split screen. Off by default. */
static int pad2_test(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("XBOX_INPUT_PAD2"); v = e && e[0] == '1'; }
    return v;
}

static uint32_t gamepad_mask(void)
{
    uint32_t m = pad2_test() ? 3u : 1u;   /* port 0: pad or keyboard */
    unsigned p;
    for (p = 1; host_input_enabled() && p < NPORTS; p++)
        if (pad_connected(p)) m |= 1u << p;
    return m;
}

static int port_of(uint32_t handle)
{
    int p;
    if (!handle) return -1;
    for (p = 0; p < NPORTS; p++)
        if (g_handle[p] == handle) return p;
    return -1;
}

/* XBOX_INPUT_AUTOPRESS=A@20,START@35,DOWN@40 -- hold a button on port 0 for
 * 300 ms at each time (seconds after the first poll). Lets a test run walk
 * through screens without anyone at the controller. Names: A B X Y BLACK
 * WHITE LT RT START BACK UP DOWN LEFT RIGHT L3 R3, and LSLEFT LSRIGHT LSUP
 * LSDOWN (the left stick pushed all the way; UP..RIGHT are the D-pad);
 * several joined by '+' are held together ("LT+WHITE@30").
 *
 * NAME@T+DxN repeats: N presses, D seconds apart, from T -- "A@18+1.5x40"
 * taps A through every default menu choice to a race in about a minute
 * instead of the two that spaced single presses took. */
static const struct { const char *name; WORD bit; int analog; } names[] = {
    { "A", 0, 0 }, { "B", 0, 1 }, { "X", 0, 2 }, { "Y", 0, 3 },
    { "BLACK", 0, 4 }, { "WHITE", 0, 5 }, { "LT", 0, 6 }, { "RT", 0, 7 },
    { "START", 0x10, -1 }, { "BACK", 0x20, -1 }, { "UP", 0x01, -1 },
    { "DOWN", 0x02, -1 }, { "LEFT", 0x04, -1 }, { "RIGHT", 0x08, -1 },
    { "L3", 0x40, -1 }, { "R3", 0x80, -1 },
    /* analog >= STICK: the left stick, analog - STICK = left, right, up, down */
    { "LSLEFT", 0, 100 }, { "LSRIGHT", 0, 101 }, { "LSUP", 0, 102 }, { "LSDOWN", 0, 103 },
};
#define STICK 100
#define NNAMES (sizeof(names) / sizeof(names[0]))

/* Live presses from the diag port (`press A 150`): the tick each button is
 * held until. Written by the diag thread, read by the game's poll. */
static volatile LONG g_live_until[NNAMES];

int xinput_hle_press(const char *name, int ms)
{
    unsigned k;
    for (k = 0; k < NNAMES; k++)
        if (!_stricmp(name, names[k].name)) {
            DWORD until = GetTickCount() + (DWORD)(ms > 0 ? ms : 150);
            /* Zero means inactive; reserve it even across the tick wrap. */
            if (!until) until = 1;
            InterlockedExchange(&g_live_until[k], (LONG)until);
            return 1;
        }
    return 0;
}

/* `list` ("LT+WHITE") names `one`. */
#define AUTOPRESS_MAX 2048            /* held combinations repeat every 250 ms in long scripts */

static int name_has(const char *list, const char *one)
{
    size_t n = strlen(one);
    while (*list) {
        const char *e = strchr(list, '+');
        size_t len = e ? (size_t)(e - list) : strlen(list);
        if (len == n && !_strnicmp(list, one, n)) return 1;
        if (!e) break;
        list = e + 1;
    }
    return 0;
}

static void autopress_hold(hle_state_t *s, WORD bit, int analog)
{
    static const SHORT x[4] = { -32767, 32767, 0, 0 }, y[4] = { 0, 0, 32767, -32767 };
    if (analog >= STICK) {
        if (x[analog - STICK]) s->Gamepad.sThumbLX = x[analog - STICK];
        if (y[analog - STICK]) s->Gamepad.sThumbLY = y[analog - STICK];
    } else if (analog >= 0) s->Gamepad.bAnalogButtons[analog] = 0xFF;
    else s->Gamepad.wButtons |= bit;
}

static void autopress_into(hle_state_t *s)
{
    static int parsed = 0, n = 0;
    static struct { DWORD at_ms; WORD bit; int analog; } ev[AUTOPRESS_MAX];
    static DWORD t0 = 0;
    DWORD now = GetTickCount();
    int i;
    unsigned k;
    for (k = 0; k < NNAMES; k++) {
        DWORD until = (DWORD)InterlockedCompareExchange(&g_live_until[k], 0, 0);
        if (live_press_pending(until, now))
            autopress_hold(s, names[k].bit, names[k].analog);
        else if (until)
            /* Do not erase a new press arriving while this poll expires one. */
            InterlockedCompareExchange(&g_live_until[k], 0, (LONG)until);
    }
    if (!parsed) {
        const char *e = getenv("XBOX_INPUT_AUTOPRESS");
        parsed = 1;
        t0 = now;
        while (e && *e && n < AUTOPRESS_MAX) {
            char name[48]; double sec;
            k = 0;
            while (*e && *e != '@' && k < sizeof(name) - 1) name[k++] = *e++;
            name[k] = 0;
            if (*e != '@') break;
            sec = strtod(e + 1, (char **)&e);
            {
                double step = 0.0;
                long reps = 1, r;
                if (*e == '+') {
                    step = strtod(e + 1, (char **)&e);
                    if (*e == 'x' || *e == 'X') reps = strtol(e + 1, (char **)&e, 10);
                    if (reps < 1) reps = 1;
                }
                for (r = 0; r < reps && n < AUTOPRESS_MAX; r++)
                    for (k = 0; k < NNAMES; k++)
                        if (name_has(name, names[k].name) && n < AUTOPRESS_MAX) {
                            ev[n].at_ms = (DWORD)((sec + step * (double)r) * 1000.0);
                            ev[n].bit = names[k].bit;
                            ev[n].analog = names[k].analog;
                            n++;
                        }
            }
            if (*e == ',') e++;
        }
        if (n) { fprintf(stderr, "  [XINPUT] autopress: %d event(s)\n", n); fflush(stderr); }
    }
    for (i = 0; i < n; i++) {
        DWORD t = now - t0;
        if (t >= ev[i].at_ms && t < ev[i].at_ms + 300)
            autopress_hold(s, ev[i].bit, ev[i].analog);
    }
}

/* ---- the replaced entry points ---- */

void sub_0017FF2C(void)   /* XInitDevices -- no USB stack to bring up */
{
    hle_trace("XInitDevices", MEM32(g_esp + 4), MEM32(g_esp + 8));
    hle_return(0, 8);
}

void sub_00180C59(void)   /* XGetDevices */
{
    uint32_t type = MEM32(g_esp + 4);
    uint32_t mask = (type == XPP_TYPE_GAMEPAD) ? gamepad_mask() : 0u;
    if (type) {                            /* what the real one leaves behind */
        MEM32(type + 0) = mask;
        MEM32(type + 4) = 0;
        MEM32(type + 8) = mask;
    }
    hle_return(mask, 4);
}

void sub_00180C7B(void)   /* XGetDeviceChanges */
{
    uint32_t type = MEM32(g_esp + 4), pins = MEM32(g_esp + 8), prem = MEM32(g_esp + 12);
    uint32_t cur = (type == XPP_TYPE_GAMEPAD) ? gamepad_mask() : 0u;
    uint32_t prev = type ? MEM32(type + 8) : 0u;
    uint32_t ins = cur & ~prev, rem = prev & ~cur;
    if (pins) MEM32(pins) = ins;
    if (prem) MEM32(prem) = rem;
    if (type) { MEM32(type + 0) = cur; MEM32(type + 4) = 0; MEM32(type + 8) = cur; }
    hle_return((ins | rem) ? 1u : 0u, 12);
}

void sub_00180916(void)   /* XInputOpen */
{
    uint32_t type = MEM32(g_esp + 4), port = MEM32(g_esp + 8);
    uint32_t h = 0;
    if (type == XPP_TYPE_GAMEPAD && port < NPORTS && (gamepad_mask() & (1u << port))) {
        if (!g_handle[port]) g_handle[port] = xbox_HeapAlloc(0x100, 16);
        h = g_handle[port];
    }
    hle_trace("XInputOpen port/handle", port, h);
    hle_return(h, 16);
}

void sub_0018098B(void)   /* XInputClose -- the handle block is kept for reuse */
{
    hle_return(0, 4);
}

void sub_00180997(void)   /* XInputGetCapabilities */
{
    uint32_t h = MEM32(g_esp + 4), caps = MEM32(g_esp + 8);
    int port = port_of(h);
    uint32_t rc = ERR_NOT_CONNECTED;
    if (port >= 0 && caps) {
        int i;
        /* XINPUT_CAPABILITIES: BYTE SubType; WORD Reserved;
         * XINPUT_GAMEPAD In (18 bytes); XINPUT_RUMBLE Out (4 bytes) = 25 */
        for (i = 0; i < 25; i++) MEM8(caps + i) = 0;
        MEM8(caps + 0) = 1;                          /* XINPUT_DEVSUBTYPE_GC_GAMEPAD */
        MEM16(caps + 3) = 0x00FF;                    /* every digital button */
        for (i = 0; i < 8; i++) MEM8(caps + 5 + i) = 0xFF;
        for (i = 0; i < 4; i++) MEM16(caps + 13 + 2 * i) = 0xFFFF;
        MEM16(caps + 21) = 0xFFFF;                   /* both rumble motors */
        MEM16(caps + 23) = 0xFFFF;
        rc = 0;
    }
    hle_return(rc, 8);
}

/* Nintendo menu buttons (OT_MENU_AB, default on the Switch; nv2a_btnicons.h):
 * the controller is read by position, so the game's A (confirm) is the
 * Switch's B. In every menu A and B are swapped, so Switch A confirms and
 * Switch B goes back: the front end, and in a race its pre-race screen
 * (race state 1), the pause menu (gameplay frozen) and everything from the
 * end of the race on (state 5+). While riding (states 2-4: start, countdown,
 * race; not paused) nothing changes and every button stays where it was.
 * When the swap turns on or off with A or B held, both stay released until
 * the player lets go: the press that started a race, or ended one, must not
 * arrive as the other button on the next screen. */
#define APP_GLOBAL 0x001E3C7Cu
/* GameState_ShouldSkipGameplayTick 0xAB170 (thiscall on InGameState, reads
 * only): nonzero while the gameplay tick is frozen (pause, blocking overlay,
 * lesson text). As fps_cap.c calls it. */
void sub_000AB170(void);
static int gameplay_frozen(uint32_t st)
{
    uint32_t sv[7] = { g_eax, g_ecx, g_edx, g_ebx, g_esi, g_edi, g_seh_ebp }, esp0 = g_esp;
    int r;
    g_ecx = st;
    g_esp -= 4; MEM32(g_esp) = 0;          /* fake return address */
    sub_000AB170();
    r = (g_eax & 0xFFu) != 0;
    g_esp = esp0;
    g_eax = sv[0]; g_ecx = sv[1]; g_edx = sv[2]; g_ebx = sv[3]; g_esi = sv[4]; g_edi = sv[5]; g_seh_ebp = sv[6];
    return r;
}

/* What riding() saw, for the [MENU_AB] state log (port 0). */
static struct { uint32_t vt, lvl, race, rs; int ingame, frozen; } s_seen;

/* 1 while the player rides (buttons by position), 0 in any menu. */
static int riding(void)
{
    uint32_t app = MEM32(APP_GLOBAL), st, vt, lvl, race, rs;
    memset(&s_seen, 0, sizeof s_seen);
    s_seen.frozen = -1;
    if (app < 0x1000u) return 0;
    st = MEM32(app + 4u);
    if (st < 0x1000u) return 0;
    vt = MEM32(st);
    s_seen.vt = vt;
    if (vt < 0x1000u || MEM32(vt + 0x18u) != 0x000AB610u) return 0;   /* not InGameState: front end */
    s_seen.ingame = 1;
    lvl = MEM32(app + 0x72Cu);
    race = lvl >= 0x1000u ? MEM32(lvl + 0x1Cu) : 0;
    s_seen.lvl = lvl; s_seen.race = race;
    if (race < 0x1000u) return 0;
    rs = MEM32(race + 0x1Cu);              /* 1 PreRace, 2 StartRace, 3 Countdown, 4 Race, 5 EndRace... */
    s_seen.rs = rs;
    {   /* After EndRace the title puts the same race back in state 4 to play
         * the replay behind the results, Top 5 and Next Event screens: menus
         * still. A new race or a restart goes through state 0/1 first (seen on
         * hardware), and another level is another race object.
         * Not in a lesson (game mode 6, GameMode_Current 0x1DEC94): it goes
         * through states 6 and 7 before the rider is let go in state 4, and
         * between its steps through 9 / 10 and back to 4 (seen on hardware),
         * none of them a race's end. Taken as one, the whole lesson was a menu
         * and kept A and B swapped while riding. There the lesson's text and
         * prompts are caught as frozen gameplay, as the pause menu is. */
        static uint32_t s_ended_race;
        if (MEM32(0x001DEC94u) == 6u) s_ended_race = 0;
        else if (rs >= 5u) s_ended_race = race;
        else if (rs <= 1u || race != s_ended_race) s_ended_race = 0;
        if (s_ended_race) return 0;
    }
    if (rs < 2u || rs > 4u) return 0;
    s_seen.frozen = gameplay_frozen(st);
    return !s_seen.frozen;
}

/* One line each time what decides the A/B swap changes (port 0 only). */
static void menu_ab_trace(int swap)
{
    static struct { uint32_t vt, lvl, race, rs; int ingame, frozen, swap; } last = { 1, 1, 1, 1, 1, 1, 1 };
    if (last.vt == s_seen.vt && last.lvl == s_seen.lvl && last.race == s_seen.race && last.rs == s_seen.rs &&
        last.ingame == s_seen.ingame && last.frozen == s_seen.frozen && last.swap == swap) return;
    fprintf(stderr, "  [MENU_AB] state: ingame %d race state %u frozen %d (state vt %08X level %08X race %08X) -> %s\n",
            s_seen.ingame, s_seen.rs, s_seen.frozen, s_seen.vt, s_seen.lvl, s_seen.race,
            swap ? "menu" : "riding");
    last.vt = s_seen.vt; last.lvl = s_seen.lvl; last.race = s_seen.race; last.rs = s_seen.rs;
    last.ingame = s_seen.ingame; last.frozen = s_seen.frozen; last.swap = swap;
}

static void menu_ab(int port, ControlsPad *cp)
{
    static int s_prev[NPORTS] = { -1, -1, -1, -1 };
    static int s_block[NPORTS];
    int swap;
    BYTE t;
    if (!btnicons_menu_ab() || port < 0 || port >= NPORTS) return;
    swap = !riding();
    if (port == 0) menu_ab_trace(swap);
    if (swap != s_prev[port]) {
        if (s_prev[port] >= 0 && (cp->analog[0] || cp->analog[1])) s_block[port] = 1;
        if (port == 0 && s_prev[port] >= 0)
            fprintf(stderr, "  [MENU_AB] %s\n", swap ?"menu: A confirm, B back" : "riding: buttons by position");
        s_prev[port] = swap;
    }
    if (s_block[port]) {
        if (cp->analog[0] || cp->analog[1]) { cp->analog[0] = cp->analog[1] = 0; return; }
        s_block[port] = 0;
    }
    if (swap) { t = cp->analog[0]; cp->analog[0] = cp->analog[1]; cp->analog[1] = t; }
}

void sub_00180B89(void)   /* XInputGetState */
{
    uint32_t h = MEM32(g_esp + 4), ps = MEM32(g_esp + 8);
    int port = port_of(h);
    hle_state_t s;
    uint32_t rc = ERR_NOT_CONNECTED;
    memset(&s, 0, sizeof(s));
    if (port >= 0) {
        ControlsPad cp;
        memset(&cp, 0, sizeof cp);
        if (host_input_enabled() && controls_read_pad((DWORD)port, &cp)) rc = 0;
        else g_pad_present[port] = 0;
        menu_ab(port, &cp);             /* the controller only, before the keyboard */
        if (port == 0) {
            if (host_input_enabled()) controls_read_keyboard(&cp);
            rc = 0;
        }
        s.Gamepad.wButtons = cp.buttons;
        memcpy(s.Gamepad.bAnalogButtons, cp.analog, 8);
        s.Gamepad.sThumbLX = cp.lx;
        s.Gamepad.sThumbLY = cp.ly;
        s.Gamepad.sThumbRX = cp.rx;
        s.Gamepad.sThumbRY = cp.ry;
        if (port == 0) autopress_into(&s);
        if (port == 0 && np_rb_pad_muted()) memset(&s.Gamepad, 0, sizeof s.Gamepad);
        if (port == 1 && pad2_test()) {
            rc = 0;
            autopress_into(&s);
        }
    }
    if (rc == 0 && ps) {
        int i;
        static DWORD packet = 0;
        static WORD last_buttons = 0xFFFF;
        MEM32(ps + 0) = ++packet;
        MEM16(ps + 4) = s.Gamepad.wButtons;
        for (i = 0; i < 8; i++) MEM8(ps + 6 + i) = s.Gamepad.bAnalogButtons[i];
        MEM16(ps + 14) = (uint16_t)s.Gamepad.sThumbLX;
        MEM16(ps + 16) = (uint16_t)s.Gamepad.sThumbLY;
        MEM16(ps + 18) = (uint16_t)s.Gamepad.sThumbRX;
        MEM16(ps + 20) = (uint16_t)s.Gamepad.sThumbRY;
        {   /* one line per change of what is held, so input is visible */
            WORD held = s.Gamepad.wButtons;
            for (i = 0; i < 8; i++) if (s.Gamepad.bAnalogButtons[i] > 30) held |= (WORD)(0x100u << i);
            if (held != last_buttons && port == 0) {
                last_buttons = held;
                /* Its own budget: sharing hle_trace's 24-line cap with the
                 * init chatter hid every press after the fifth, which read as
                 * the game no longer polling input. */
                static LONG held_lines = 0;
                if (held && InterlockedIncrement(&held_lines) <= 400) {
                    fprintf(stderr, "  [XINPUT] input port0 held 0x%08X\n", (unsigned)held);
                    fflush(stderr);
                }
            }
        }
    }
    hle_return(rc, 8);
}

void sub_00180BFA(void)   /* XInputSetState -- rumble, completed at once */
{
    uint32_t h = MEM32(g_esp + 4), fb = MEM32(g_esp + 8);
    int port = port_of(h);
    if (port >= 0 && fb) {
        XINPUT_VIBRATION v;
        v.wLeftMotorSpeed  = MEM16(fb + 0x42);   /* after the 0x42-byte feedback header */
        v.wRightMotorSpeed = MEM16(fb + 0x44);
        if (host_input_enabled())
            XInputSetState((DWORD)port, &v);
        MEM32(fb + 0) = 0;       /* Header.dwStatus: done (the title polls it) */
    }
    hle_return(port >= 0 ? ERR_IO_PENDING : ERR_NOT_CONNECTED, 8);
}

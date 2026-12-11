/*
 * fps30 -- races at a steady 30 FPS, the game's logic still at 60 Hz, so the
 * Switch holds a smooth race on its stock clocks (no overclock needed).
 *
 * The game's main loop 0xAA1A0 runs "N ticks then 1 render" (fps_cap.h):
 * each 60 Hz tick updates physics, controls and the clock, and the render
 * (InGameState vt+0x18 = 0xAB610) draws the latest state. On the stock CPU
 * clock (1020 MHz) a tick plus a render does not fit in 16.7 ms on every
 * frame, so the game drops frames unevenly (an uneven 40-55 FPS reads as
 * stutter). Here, in races, every other render is left out: two ticks, one
 * render, as the game's own frame skip does it (0xAB610 with [state+0x6C] > 0
 * steps the audio for the tick and draws nothing). The game plays exactly as
 * at 60 -- same physics, same input timing -- and the render and the GPU
 * get twice the time.
 *
 * A render left out still steps the race's audio for its tick (the mixer's
 * volume fades step once per call, as at 60) and the ticks it saw are not
 * counted again by the next one ([state+0x4C], ticks since the last render,
 * is cleared). The menus (0x7CBD0) keep 60.
 *
 * Presentation: with the Vulkan renderer the frames of a race are shown on a
 * 30 Hz grid (vkd_set_present_hz), so each stays on screen for exactly two
 * refreshes even when the pump's frame time varies.
 *
 *   OT_FPS30=2   races at 30, always (the Switch default)
 *            3   adaptive: 30, and 60 while one tick plus one render stay
 *                under OT_FPS60_WORK ms (default 13) for OT_FPS60_HOLD s
 *                (default 2); back to 30 at once on late frames, and the
 *                wait before the next try doubles after a short stint at 60
 *                (2 s up to 30 s). Logged as [FPS60].
 *            0   off: every render, as before (the PC default)
 *   OT_FPS30_PACE=0   no 30 Hz presentation grid (the renders only)
 *
 * Off by itself when a frame rate cap above 60 is on (fps_cap.h), which
 * renders between ticks instead.
 */
#ifndef OT_FPS30_H
#define OT_FPS30_H

extern int g_fps30_on;

void fps30_init(void);
void (*fps30_lookup(unsigned int xbox_va))(void);

#endif

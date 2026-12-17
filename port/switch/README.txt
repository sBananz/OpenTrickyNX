SSX Tricky for Nintendo Switch (SSXTNX) 1.0.0
=============================================

A native Switch port of SSX Tricky (USA Xbox version), built from a static
recompilation of the game. It runs as homebrew (.nro): widescreen, Switch
controls and button prompts, rumble and two players, on the console's
normal clocks.

SSXTNX is a fork of OpenTrickyNX by DevCrashDay
(https://github.com/DevCrashDay/OpenTrickyNX), the SSX Tricky Switch port,
which is built on OpenTricky by GiZcesi (https://github.com/GiZcesi/OpenTricky)
and SSX Tricky PC by MatiasRiveraC. The port is their work; this fork adds
QoL changes and the installer, with DevCrashDay's permission.

This package does NOT contain the game's data. You need your own copy
of the USA (NTSC) Xbox disc.


WHAT YOU NEED
-------------
- A Switch running custom firmware (Atmosphere) with the Homebrew Menu.
- Your own dump of the USA Xbox SSX Tricky disc: default.xbe and the
  data folder next to it.
- About 3.5 GB free on the SD card.


INSTALLING
----------
The installer (https://sbananz.github.io/SSXTNX-installer/) makes a zip
with everything in place: extract it to the root of the SD card. By hand:

1. Copy the "ssxtnx" folder to sdmc:/switch/ on your SD card.
   You should end up with:

     sdmc:/switch/ssxtnx/SSXTNX.nro
     sdmc:/switch/ssxtnx/SSX Tricky env.txt
     sdmc:/switch/ssxtnx/README.txt

2. Copy your disc dump into a "game" folder next to it:

     sdmc:/switch/ssxtnx/game/default.xbe
     sdmc:/switch/ssxtnx/game/data/...

3. Start the Homebrew Menu by opening a game while holding R
   (title override). Don't use the Album: homebrew started from there
   doesn't get enough memory to run the game.

4. Pick SSX Tricky (SSXTNX).

Coming from OpenTrickyNX (sdmc:/switch/opentricky/)? On its first start
SSXTNX moves your saves over from opentricky/Saves by itself. After that
you can delete the old opentricky folder.


CONTROLS
--------
Riding, by position like the Xbox pad (Switch B is where the Xbox A was,
and so on); the on-screen prompts show the Switch button to press:

  B            Jump
  Y            Boost / tweak
  L R ZL ZR    Grabs (together for more grabs)
  Left stick   Turn, crouch
  D-pad        Spins and flips
  -            Reset
  +            Pause

Menus: A confirm, B back. Rumble works on every connected controller.

Two players: connect a second controller, or hold - and + together to
open the console's Controllers screen and choose players 1 and 2 (a
Joy-Con each, held sideways, works). Then pick a two-player event.


SETTINGS
--------
Every setting is in "SSX Tricky env.txt", each one explained. Open it with
Notepad; to turn a setting on, remove the # in front of it. Popular ones:

  XBOX_SHOW_FPS=1        the frame rate in the corner
  OT_CPU_MHZ=1785, OT_GPU_MHZ=768, OT_MEM_MHZ=1600
                         overclock, for 60 FPS races (with OT_FPS30=0)
  OT_MENU_AB=0           menus by position too, as on the Xbox pad
  XBOX_BUTTON_ICONS=0    the original Xbox button prompts

Races are drawn at 30 FPS on the normal clocks, with the game still
running at its original 60 Hz underneath; menus run at 60.


SAVES
-----
Your saves are in sdmc:/switch/ssxtnx/Saves/. Don't delete that folder.
To update, replace only SSXTNX.nro (the installer's update zip does that).


IF SOMETHING GOES WRONG
-----------------------
- "Not enough memory": start it by holding R over a game, not from the
  Album.
- Black screen: XBOX_VK_PRESENT=fb in the settings file.
- Report bugs at https://github.com/sBananz/OpenTrickyNX/issues with what
  you did, what happened, and SSXTNX.log from sdmc:/switch/ssxtnx/.


CREDITS
-------
OpenTrickyNX by DevCrashDay (the Switch port), OpenTricky by GiZcesi,
SSX Tricky PC by MatiasRiveraC, xboxrecomp by sp00nznet, xemu, devkitPro,
libnx, SDL and Mesa. Switch QoL from SSX3NX (sBananz). Made with AI
assistance from Claude (Anthropic).

SSX Tricky (c) 2001 Electronic Arts Inc., developed by EA Canada. SSXTNX is
an unofficial fan project, not affiliated with or endorsed by Electronic
Arts, EA Canada, Microsoft or Nintendo. The files in game/ are your own
copy of the game: don't share them.

Source code: https://github.com/sBananz/OpenTrickyNX (GPL-3.0-only)
